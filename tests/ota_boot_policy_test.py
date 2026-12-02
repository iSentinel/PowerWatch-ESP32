"""Synthetic restart/rollback matrix; never reads or writes device flash."""
from dataclasses import replace
import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from ota_boot_policy import (Decision, Health, Identity, ImageState, Journal,
                             Observation, Stage, reconcile)

OLD = Identity("1.2.2", 7, "a" * 64, 0)
NEW = Identity("1.2.3", 8, "b" * 64, 1)
STABLE = Journal(OLD, Stage.STABLE)
PREPARED = Journal(OLD, Stage.PREPARED, NEW)
APPROVED = Journal(OLD, Stage.APPROVED, NEW)


def observation(identity, state, health=Health.UNKNOWN, other=ImageState.UNKNOWN):
    """Construct qualified synthetic evidence, not real hardware evidence."""
    return Observation(identity, identity.slot, state, other, health,
                       True, True, True)


class BootPolicyTests(unittest.TestCase):
    """Never advance confirmed identity before durable approval and valid boot."""

    def test_stable(self):
        self.assertIs(reconcile(STABLE, observation(OLD, ImageState.VALID)),
                      Decision.STABLE)
        self.assertIs(reconcile(STABLE, observation(NEW, ImageState.VALID)),
                      Decision.LOCK)

    def test_candidate_progress(self):
        pending = observation(NEW, ImageState.PENDING_VERIFY)
        healthy = replace(pending, health=Health.PASS)
        valid = replace(healthy, running_state=ImageState.VALID)
        self.assertIs(reconcile(PREPARED, pending), Decision.WAIT_HEALTH)
        self.assertIs(reconcile(PREPARED, healthy), Decision.RECORD_APPROVAL)
        self.assertIs(reconcile(APPROVED, healthy), Decision.MARK_VALID)
        self.assertIs(reconcile(PREPARED, valid), Decision.LOCK)
        self.assertIs(reconcile(APPROVED, valid), Decision.COMMIT_FLOOR)
        self.assertIs(reconcile(APPROVED, replace(valid, health=Health.UNKNOWN)),
                      Decision.LOCK)

    def test_rollback(self):
        for journal in (PREPARED, APPROVED):
            with self.subTest(journal=journal.stage):
                failed = observation(NEW, ImageState.PENDING_VERIFY, Health.FAIL)
                self.assertIs(reconcile(journal, failed), Decision.REQUEST_ROLLBACK)
                for state in (ImageState.INVALID, ImageState.ABORTED):
                    old = replace(observation(OLD, ImageState.VALID, other=state),
                                  other_identity=NEW, other_verified=True)
                    self.assertIs(reconcile(journal, old),
                                  Decision.CLEAR_FAILED_CANDIDATE)
                old = observation(OLD, ImageState.VALID, other=ImageState.NEW)
                self.assertIs(reconcile(journal, old), Decision.LOCK)

    def test_failed_candidate_binding(self):
        for stage in (PREPARED, APPROVED):
            for state in (ImageState.INVALID, ImageState.ABORTED):
                good = replace(observation(OLD, ImageState.VALID, other=state),
                               other_identity=NEW, other_verified=True)
                self.assertIs(reconcile(stage, good), Decision.CLEAR_FAILED_CANDIDATE)
                for identity in (None, OLD, replace(NEW, slot=0),
                                 replace(NEW, slot=True), replace(NEW, sequence=9),
                                 replace(NEW, version="1.2.4"),
                                 replace(NEW, sha256="c" * 64)):
                    with self.subTest(stage=stage.stage, state=state, identity=identity):
                        self.assertIs(reconcile(stage, replace(good, other_identity=identity)),
                                      Decision.LOCK)
                for flag in (False, None, 1):
                    self.assertIs(reconcile(stage, replace(good, other_verified=flag)),
                                  Decision.LOCK)
                for wrong_state in (ImageState.NEW, ImageState.UNKNOWN,
                                    ImageState.VALID, ImageState.PENDING_VERIFY):
                    self.assertIs(reconcile(stage, replace(good, other_state=wrong_state)),
                                  Decision.LOCK)

    def test_power_interruption_matrix(self):
        for stage in (PREPARED, APPROVED):
            for state in ImageState:
                with self.subTest(stage=stage.stage, state=state):
                    observed = observation(NEW, state, Health.PASS)
                    expected = Decision.LOCK
                    if state is ImageState.PENDING_VERIFY:
                        expected = (Decision.RECORD_APPROVAL if stage == PREPARED
                                    else Decision.MARK_VALID)
                    if state is ImageState.VALID and stage == APPROVED:
                        expected = Decision.COMMIT_FLOOR
                    self.assertIs(reconcile(stage, observed), expected)

    def test_external_evidence(self):
        good = observation(NEW, ImageState.VALID, Health.PASS)
        for field in ("journal_verified", "boot_verified", "image_verified"):
            for flag in (False, 1, None):
                with self.subTest(field=field, flag=flag):
                    self.assertIs(reconcile(APPROVED, replace(good, **{field: flag})),
                                  Decision.LOCK)

    def test_identity_and_slot_faults(self):
        good = observation(NEW, ImageState.VALID, Health.PASS)
        for identity in (replace(NEW, sha256="c" * 64),
                         replace(NEW, sequence=9), replace(NEW, version="1.2.4"),
                         replace(NEW, slot=0), replace(NEW, slot=True)):
            self.assertIs(reconcile(APPROVED, replace(good, running=identity)),
                          Decision.LOCK)
        self.assertIs(reconcile(APPROVED, replace(good, selected_slot=0)),
                      Decision.LOCK)

    def test_invalid_journals(self):
        good = observation(NEW, ImageState.VALID, Health.PASS)
        for candidate in (None, replace(NEW, sequence=7),
                          replace(NEW, version="1.2.2"), replace(NEW, slot=0),
                          replace(NEW, sha256=OLD.sha256)):
            self.assertIs(reconcile(replace(APPROVED, candidate=candidate), good),
                          Decision.LOCK)
        self.assertIs(reconcile(Journal(OLD, Stage.STABLE, NEW), good),
                      Decision.LOCK)


if __name__ == "__main__":
    unittest.main(verbosity=2)
