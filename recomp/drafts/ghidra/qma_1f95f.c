/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_1adf at 2de8:1adf
 * Census entries: 25F8:1ADF
 */


undefined2 __cdecl16far FUN_2de8_1adf(int param_1,int param_2,int param_3,int param_4)

{
  byte *pbVar1;
  undefined2 uVar2;
  
  pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
  *pbVar1 = *pbVar1 | 2;
  if (param_3 != param_1) {
    uVar2 = FUN_2de8_1bbb();
    return uVar2;
  }
  if (param_4 != param_2) {
    uVar2 = FUN_2de8_1bbb();
    return uVar2;
  }
  return 0;
}

