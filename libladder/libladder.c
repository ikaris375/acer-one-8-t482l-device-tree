/*
 * Minimal no-op stub for MediaTek's libladder backtrace helper.
 * Prebuilt VNDK 29 libladder.so references unwindstack::Unwinder::FormatFrame,
 * which was removed in Android 16's libunwindstack.so.
 */

void UnwindCurProcessBT(void) {}
void UnwindCurProcessBT_Vector(void) {}
void UnwindCurThreadBT(void) {}
void UnwindThreadBT(void) {}
