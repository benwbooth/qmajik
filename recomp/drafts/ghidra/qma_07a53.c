/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_0573 at 174e:0573
 * Census entries: 0F5E:0573
 */


int __cdecl16far FUN_174e_0573(int param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    iVar1 = 1;
  }
  else {
    iVar1 = FUN_4eff_001e(0x4fe3);
    iVar1 = FUN_1000_411d(0x4eff,iVar1,iVar1 >> 0xf,param_1,param_1 >> 0xf);
    iVar1 = iVar1 + 1;
  }
  return iVar1;
}

