// No-op stubs for legacy Android 10 libunwindstack symbols referenced by prebuilt libaedv.so.
extern "C" {
void _shim_unwind_stub1(void) asm("_ZN11unwindstack4Maps5ParseEv");
void _shim_unwind_stub2(void) asm("_ZN11unwindstack4Regs15CreateFromLocalEv");
void _shim_unwind_stub3(void) asm("_ZN11unwindstack6Memory19CreateProcessMemoryEi");
void _shim_unwind_stub4(void) asm("_ZN11unwindstack7MapInfoD1Ev");
void _shim_unwind_stub5(void) asm("_ZN11unwindstack8Unwinder11FormatFrameEm");
void _shim_unwind_stub6(void) asm("_ZN11unwindstack8Unwinder6UnwindEPKNSt3__16vectorINS1_12basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEENS6_IS8_EEEESC_");
void _shim_unwind_stub7(void) asm("_ZNK11unwindstack10RemoteMaps11GetMapsFileEv");

void _shim_unwind_stub1(void) {}
void _shim_unwind_stub2(void) {}
void _shim_unwind_stub3(void) {}
void _shim_unwind_stub4(void) {}
void _shim_unwind_stub5(void) {}
void _shim_unwind_stub6(void) {}
void _shim_unwind_stub7(void) {}

void* _shim_unwind_vtable[4] asm("_ZTVN11unwindstack4MapsE") = {0, 0, 0, 0};
}
