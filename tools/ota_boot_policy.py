"""Offline boot reconciliation model; no SDK calls or persistent writes."""
from dataclasses import dataclass
from enum import Enum, auto

from ota_manifest import MAX_SEQUENCE, digest, release_version


class Stage(Enum):
    """Durable journal stages, not SDK image states."""

    STABLE = auto()
    PREPARED = auto()
    APPROVED = auto()


class ImageState(Enum):
    """Subset of externally observed SDK image states."""

    UNKNOWN = auto()
    NEW = auto()
    PENDING_VERIFY = auto()
    VALID = auto()
    INVALID = auto()
    ABORTED = auto()


class Health(Enum):
    """Current qualified local health evidence."""

    UNKNOWN = auto()
    PASS = auto()
    FAIL = auto()


class Decision(Enum):
    """Proposed next action only; no permission to perform device I/O."""

    LOCK = auto()
    STABLE = auto()
    WAIT_HEALTH = auto()
    RECORD_APPROVAL = auto()
    MARK_VALID = auto()
    REQUEST_ROLLBACK = auto()
    COMMIT_FLOOR = auto()
    CLEAR_FAILED_CANDIDATE = auto()


@dataclass(frozen=True)
class Identity:
    """Exact release identity and reviewed OTA slot."""

    version: str
    sequence: int
    sha256: str
    slot: int


@dataclass(frozen=True)
class Journal:
    """Externally verified durable state, never reconstructed from a label."""

    confirmed: Identity
    stage: Stage
    candidate: Identity | None = None


@dataclass(frozen=True)
class Observation:
    """External evidence; caller must independently verify every field."""

    running: Identity
    selected_slot: int
    running_state: ImageState
    other_state: ImageState = ImageState.UNKNOWN
    health: Health = Health.UNKNOWN
    journal_verified: bool = False
    boot_verified: bool = False
    image_verified: bool = False
    other_identity: Identity | None = None
    other_verified: bool = False


def valid_identity(value):
    """Require a valid release identity, including canonical slot and digest."""
    if not isinstance(value, Identity):
        return False
    try:
        release_version(value.version)
    except ValueError:
        return False
    return (
        type(value.sequence) is int and 1 <= value.sequence <= MAX_SEQUENCE
        and type(value.slot) is int and value.slot in (0, 1)
        and digest(value.sha256, 64) and value.sha256 != "0" * 64
    )


def valid_journal(value):
    """Reject inconsistent state and non-increasing candidate releases."""
    if not isinstance(value, Journal) or not valid_identity(value.confirmed):
        return False
    if value.stage is Stage.STABLE:
        return value.candidate is None
    if value.stage not in (Stage.PREPARED, Stage.APPROVED):
        return False
    old, new = value.confirmed, value.candidate
    return (
        valid_identity(new) and old.slot != new.slot and old.sha256 != new.sha256
        and old.sequence < new.sequence
        and release_version(old.version) < release_version(new.version)
    )


def candidate_decision(journal, observed):
    """Reconcile a running candidate; require durable approval before validity."""
    if observed.running_state is ImageState.VALID:
        return (Decision.COMMIT_FLOOR if journal.stage is Stage.APPROVED
                and observed.health is Health.PASS else Decision.LOCK)
    if observed.running_state is not ImageState.PENDING_VERIFY:
        return Decision.LOCK
    if observed.health is Health.FAIL:
        return Decision.REQUEST_ROLLBACK
    if observed.health is not Health.PASS:
        return Decision.WAIT_HEALTH
    return (Decision.RECORD_APPROVAL if journal.stage is Stage.PREPARED
            else Decision.MARK_VALID)


def reconcile(journal, observed):
    """Choose one offline intent from exact verified journal and boot evidence."""
    if not valid_journal(journal) or not isinstance(observed, Observation):
        return Decision.LOCK
    if not all(gate is True for gate in (observed.journal_verified,
                                       observed.boot_verified,
                                       observed.image_verified)):
        return Decision.LOCK
    if (not valid_identity(observed.running)
            or type(observed.selected_slot) is not int
            or observed.selected_slot != observed.running.slot
            or not isinstance(observed.health, Health)):
        return Decision.LOCK
    if observed.running == journal.confirmed:
        if observed.running_state is not ImageState.VALID:
            return Decision.LOCK
        if journal.stage is Stage.STABLE:
            return Decision.STABLE
        if (observed.other_verified is True
                and observed.other_state in (ImageState.INVALID, ImageState.ABORTED)
                and valid_identity(observed.other_identity)
                and observed.other_identity == journal.candidate):
            return Decision.CLEAR_FAILED_CANDIDATE
        return Decision.LOCK
    if journal.candidate is not None and observed.running == journal.candidate:
        return candidate_decision(journal, observed)
    return Decision.LOCK
