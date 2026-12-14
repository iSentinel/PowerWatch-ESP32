#pragma once

namespace powerwatch {
// Offline checks that call each module with arguments it must refuse.
// They prove the modules are linked and stay disabled; they do not test
// hardware. Returns false at the first unexpected answer.
bool run_boot_smoke();
}
