/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_3cfd at 3f51:3cfd
 * Census entries: 3761:3CFD
 */


undefined2 __cdecl16far FUN_3f51_3cfd(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int *piVar2;
  undefined2 *puVar3;
  int in_DX;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  int iVar8;
  undefined2 uVar9;
  int local_4;
  
  uVar9 = 0x4fe3;
  FUN_227b_0076(0x4fe3);
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  iVar8 = (int)((ulong)*(undefined4 *)*(undefined4 *)(iVar4 + 0x1c) >> 0x10);
  iVar5 = (int)*(undefined4 *)*(undefined4 *)(iVar4 + 0x1c);
  if (iVar5 != 0 || iVar8 != 0) {
    FUN_227b_00cb(iVar5,iVar8,0,0,uVar9,iVar5);
  }
  uVar1 = *(undefined4 *)((int)*(undefined4 *)(iVar4 + 0x1c) + 4);
  iVar8 = (int)((ulong)uVar1 >> 0x10);
  iVar5 = (int)uVar1;
  if (iVar5 != 0 || iVar8 != 0) {
    piVar2 = (int *)*(undefined4 *)(iVar4 + 0x1c);
    in_DX = ((int *)piVar2)[1];
    if ((in_DX != iVar8) || (*piVar2 != iVar5)) {
      uVar9 = (undefined2)((ulong)*(undefined4 *)(iVar4 + 0x1c) >> 0x10);
      iVar6 = (int)*(undefined4 *)(iVar4 + 0x1c);
      in_DX = *(int *)(iVar6 + 10);
      if ((in_DX != iVar8) || (*(int *)(iVar6 + 8) != iVar5)) {
        FUN_227b_00cb(iVar5,iVar8,0,0);
      }
    }
  }
  if (DAT_5a14_0ec4 != 0) {
    if (DAT_5a14_0ec4 < 2) {
      piVar2 = (int *)*(undefined4 *)(iVar4 + 0x1c);
      local_4 = ((int *)piVar2)[1];
      iVar5 = *piVar2;
      if (local_4 == 0 && iVar5 == 0) {
        uVar1 = *(undefined4 *)((int)*(undefined4 *)(iVar4 + 0x1c) + 4);
        local_4 = (int)((ulong)uVar1 >> 0x10);
        iVar5 = (int)uVar1;
      }
    }
    else {
      iVar5 = FUN_227b_0453(0x58b,0x60d9,1);
      local_4 = in_DX;
    }
    if (iVar5 != 0 || local_4 != 0) {
      iVar8 = FUN_3f51_3ec7(0x227b,iVar5,local_4,(int)param_2,param_2._2_2_);
      if ((iVar8 != 0) && (iVar8 = FUN_174e_0573(100), iVar8 < *(int *)((int)param_2 + 0x12) * 2)) {
        uVar9 = (undefined2)((ulong)*(undefined4 *)(iVar4 + 0x1c) >> 0x10);
        iVar8 = (int)*(undefined4 *)(iVar4 + 0x1c);
        if ((*(int *)(iVar8 + 6) == local_4) && (*(int *)(iVar8 + 4) == iVar5)) {
          uVar9 = (undefined2)((ulong)*(undefined4 *)(iVar4 + 0x1c) >> 0x10);
          iVar8 = (int)*(undefined4 *)(iVar4 + 0x1c);
          *(undefined2 *)(iVar8 + 6) = 0;
          *(undefined2 *)(iVar8 + 4) = 0;
        }
        piVar2 = (int *)*(undefined4 *)(iVar4 + 0x1c);
        if ((((int *)piVar2)[1] == local_4) && (*piVar2 == iVar5)) {
          puVar3 = (undefined2 *)*(undefined4 *)(iVar4 + 0x1c);
          ((undefined2 *)puVar3)[1] = 0;
          *puVar3 = 0;
        }
        FUN_437f_06be(iVar5,local_4);
        FUN_4625_1249(0xe);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x5b0,0x60d9);
      }
      return 0;
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x598,0x60d9);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x57a,0x60d9);
}

