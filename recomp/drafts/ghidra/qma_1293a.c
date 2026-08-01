/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_018a at 227b:018a
 * Census entries: 1A8B:018A
 */


undefined2 __cdecl16far FUN_227b_018a(int param_1)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = 0x4fe3;
  if (DAT_6194_0971 == 2) {
    FUN_1000_0f28(4);
    FUN_4625_0f4d();
  }
  else {
    for (iVar1 = 1; iVar1 < param_1 + 1; iVar1 = iVar1 + 1) {
      for (iVar2 = 0; iVar2 < 0x18; iVar2 = iVar2 + 1) {
        FUN_1000_16bc((iVar2 + 1) * DAT_6194_098b,DAT_6194_09a3 * iVar1,DAT_5057_0110,DAT_5057_0112,
                      0,uVar3);
      }
    }
  }
  return 0;
}

