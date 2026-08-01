/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_0cde at 3844:0cde
 * Census entries: 3054:0CDE
 */


undefined2 __cdecl16far FUN_3844_0cde(undefined2 param_1,undefined2 param_2,int param_3)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  iVar1 = FUN_227b_0c00(param_1,param_2,param_3,0x4fe3);
  if (iVar1 == 0) {
    iVar1 = FUN_227b_0c00(param_1,param_2,*(undefined2 *)(param_3 * 4 + 0x3a),uVar2);
    if (iVar1 == 0) {
      iVar1 = FUN_227b_0c00(param_1,param_2,*(undefined2 *)(param_3 * 4 + 0x38),uVar2);
    }
    if (iVar1 == 0) {
      iVar1 = FUN_227b_0c00(param_1,param_2,*(undefined2 *)(*(int *)(param_3 * 4 + 0x3a) * 4 + 0x3a)
                            ,uVar2);
    }
    if (iVar1 == 0) {
      iVar1 = FUN_227b_0c00(param_1,param_2,*(undefined2 *)(*(int *)(param_3 * 4 + 0x38) * 4 + 0x38)
                            ,uVar2);
    }
    if (iVar1 == 0) {
      iVar1 = FUN_227b_0c00(param_1,param_2,
                            *(undefined2 *)
                             (*(int *)(*(int *)(param_3 * 4 + 0x3a) * 4 + 0x3a) * 4 + 0x3a));
    }
    if (iVar1 == 0) {
      iVar1 = FUN_227b_0c00(param_1,param_2,
                            *(undefined2 *)
                             (*(int *)(*(int *)(param_3 * 4 + 0x38) * 4 + 0x38) * 4 + 0x38));
    }
  }
  if (iVar1 == 0) {
    FUN_3844_0008(param_1,param_2);
  }
  return 1;
}

