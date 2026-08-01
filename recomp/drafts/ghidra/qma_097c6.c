/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_22e6 at 174e:22e6
 * Census entries: 0F5E:22E6
 */


undefined2 __cdecl16far FUN_174e_22e6(void)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  for (iVar1 = 0; iVar1 < 100; iVar1 = iVar1 + 1) {
    FUN_1af5_0afe(iVar1,0,8,DAT_5057_0120,uVar2);
    FUN_1af5_0afe(iVar1,0x31,8,DAT_5057_0120);
  }
  for (iVar1 = 0; iVar1 < 0x32; iVar1 = iVar1 + 1) {
    FUN_1af5_0afe(0,iVar1,8,DAT_5057_0120,uVar2);
    FUN_1af5_0afe(99,iVar1,8,DAT_5057_0120);
  }
  return 0;
}

