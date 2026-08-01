/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_1f8c at 1f48:1f8c
 * Census entries: 1758:1F8C
 */


undefined2 __cdecl16far FUN_1f48_1f8c(undefined4 param_1)

{
  undefined4 *puVar1;
  uint uVar2;
  uint in_DX;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined4 *local_e;
  int iStack_c;
  undefined4 *local_a;
  
  uVar9 = 0x4fe3;
  uVar8 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  uVar2 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x95,0x4fe3);
  uVar3 = in_DX | uVar2;
  if (uVar3 != 0) {
    iVar6 = *(int *)(uVar2 + 0x12) * 4;
    FUN_1d01_05c1(*(undefined2 *)(iVar6 + 0x423a),*(undefined2 *)(iVar6 + 0x423c),0x28);
    FUN_141d_2a22(iVar5,uVar8,uVar2,in_DX);
  }
  if (*(int *)(iVar5 + 0x1c) != 0 || *(int *)(iVar5 + 0x1e) != 0) {
    local_a = (undefined4 *)*(undefined4 *)(iVar5 + 0x1c);
    for (iVar6 = 0; iVar6 < 0x10; iVar6 = iVar6 + 1) {
      puVar1 = (undefined4 *)*local_a;
      while( true ) {
        local_e = (undefined4 *)puVar1;
        iStack_c = (int)((ulong)puVar1 >> 0x10);
        if (local_e == (undefined4 *)0x0 && iStack_c == 0) break;
        uVar2 = FUN_141d_2648(*(undefined2 *)(local_e + 5),*(undefined2 *)((int)local_e + 0x16),0x95
                              ,uVar9);
        uVar4 = uVar3 | uVar2;
        if (uVar4 != 0) {
          iVar7 = *(int *)(uVar2 + 0x12) * 4;
          FUN_1d01_05c1(*(undefined2 *)(iVar7 + 0x423a),*(undefined2 *)(iVar7 + 0x423c),0x28);
          FUN_141d_2ce5(local_e,iStack_c,uVar2,uVar3);
        }
        puVar1 = (undefined4 *)*puVar1;
        uVar3 = uVar4;
      }
      local_a = (undefined4 *)CONCAT22(local_a._2_2_,(undefined4 *)local_a + 1);
    }
  }
  if (*(int *)(iVar5 + 0x18) != 0 || *(int *)(iVar5 + 0x1a) != 0) {
    puVar1 = (undefined4 *)*(undefined4 *)(iVar5 + 0x18);
    while( true ) {
      local_e = (undefined4 *)puVar1;
      iStack_c = (int)((ulong)puVar1 >> 0x10);
      if (local_e == (undefined4 *)0x0 && iStack_c == 0) break;
      uVar2 = FUN_141d_2648(*(undefined2 *)(local_e + 5),*(undefined2 *)((int)local_e + 0x16),0x95,
                            uVar9);
      uVar4 = uVar3 | uVar2;
      if (uVar4 != 0) {
        iVar5 = *(int *)(uVar2 + 0x12) * 4;
        FUN_1d01_05c1(*(undefined2 *)(iVar5 + 0x423a),*(undefined2 *)(iVar5 + 0x423c),0x28);
        FUN_141d_2ce5(local_e,iStack_c,uVar2,uVar3);
      }
      puVar1 = (undefined4 *)*puVar1;
      uVar3 = uVar4;
    }
  }
  return 0;
}

