/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_0764 at 44f9:0764
 * Census entries: 3D09:0764
 */


undefined2 __cdecl16far
FUN_44f9_0764(undefined2 param_1,undefined2 param_2,int *param_3,undefined4 param_4)

{
  undefined4 *puVar1;
  int *piVar2;
  int in_DX;
  int *piVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined4 local_e;
  undefined4 *local_a;
  int iStack_8;
  undefined4 *local_6;
  
  uVar8 = 0x4fe3;
  if ((int)param_4 != 0 || param_4._2_2_ != 0) {
    while( true ) {
      piVar2 = (int *)FUN_437f_0c2c(param_1,param_2,(int)param_4,param_4._2_2_,uVar8);
      local_e = (int *)CONCAT22(in_DX,piVar2);
      piVar3 = (int *)param_3;
      uVar7 = (undefined2)((ulong)param_3 >> 0x10);
      if (piVar2 == (int *)0x0 && in_DX == 0) break;
      if (*param_3 != 0 || piVar3[1] != 0) {
        iVar5 = *param_3;
        piVar2[1] = piVar3[1];
        *local_e = iVar5;
        uVar6 = (undefined2)((ulong)*(undefined4 *)local_e >> 0x10);
        iVar5 = (int)*(undefined4 *)local_e;
        *(int *)(iVar5 + 6) = in_DX;
        *(undefined2 *)(iVar5 + 4) = piVar2;
      }
      piVar3[1] = in_DX;
      *param_3 = (int)piVar2;
    }
    if (*(int *)((int)param_4 + 0x1c) != 0 || *(int *)((int)param_4 + 0x1e) != 0) {
      local_6 = (undefined4 *)*(undefined4 *)((int)param_4 + 0x1c);
      for (iVar5 = 0; iVar5 < 0x10; iVar5 = iVar5 + 1) {
        puVar1 = (undefined4 *)*local_6;
        while( true ) {
          local_a = (undefined4 *)puVar1;
          iStack_8 = (int)((ulong)puVar1 >> 0x10);
          if (local_a == (undefined4 *)0x0 && iStack_8 == 0) break;
          while( true ) {
            piVar2 = (int *)FUN_437f_0c94(param_1,param_2,local_a,iStack_8);
            local_e = (int *)CONCAT22(in_DX,piVar2);
            if (piVar2 == (int *)0x0 && in_DX == 0) break;
            if (*param_3 != 0 || piVar3[1] != 0) {
              iVar4 = *param_3;
              piVar2[1] = piVar3[1];
              *local_e = iVar4;
              uVar8 = (undefined2)((ulong)*(undefined4 *)local_e >> 0x10);
              iVar4 = (int)*(undefined4 *)local_e;
              *(int *)(iVar4 + 6) = in_DX;
              *(undefined2 *)(iVar4 + 4) = piVar2;
            }
            piVar3[1] = in_DX;
            *param_3 = (int)piVar2;
          }
          puVar1 = (undefined4 *)*puVar1;
        }
        local_6 = (undefined4 *)CONCAT22(local_6._2_2_,(undefined4 *)local_6 + 1);
      }
    }
    puVar1 = (undefined4 *)*(undefined4 *)((int)param_4 + 0x18);
    while( true ) {
      local_a = (undefined4 *)puVar1;
      iStack_8 = (int)((ulong)puVar1 >> 0x10);
      if (local_a == (undefined4 *)0x0 && iStack_8 == 0) break;
      while( true ) {
        piVar2 = (int *)FUN_437f_0c94(param_1,param_2,local_a,iStack_8);
        local_e = (int *)CONCAT22(in_DX,piVar2);
        if (piVar2 == (int *)0x0 && in_DX == 0) break;
        if (*param_3 != 0 || piVar3[1] != 0) {
          iVar5 = *param_3;
          piVar2[1] = piVar3[1];
          *local_e = iVar5;
          uVar8 = (undefined2)((ulong)*(undefined4 *)local_e >> 0x10);
          iVar5 = (int)*(undefined4 *)local_e;
          *(int *)(iVar5 + 6) = in_DX;
          *(undefined2 *)(iVar5 + 4) = piVar2;
        }
        piVar3[1] = in_DX;
        *param_3 = (int)piVar2;
      }
      puVar1 = (undefined4 *)*puVar1;
    }
  }
  return 0;
}

