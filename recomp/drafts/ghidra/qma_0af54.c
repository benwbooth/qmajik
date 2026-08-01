/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_0004 at 1af5:0004
 * Census entries: 1305:0004
 */


undefined2 __cdecl16far FUN_1af5_0004(int param_1,int param_2,int *param_3)

{
  byte *pbVar1;
  int iVar2;
  int *piVar3;
  int *piVar4;
  int iVar5;
  undefined2 *puVar6;
  int *piVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  int *local_6;
  
  if (((int *)param_3 != (int *)0x0 || param_3._2_2_ != 0) && (((int *)param_3)[6] != 0x80)) {
    local_6 = param_3;
    while( true ) {
      uVar8 = (undefined2)((ulong)local_6 >> 0x10);
      piVar4 = (int *)local_6;
      if ((*local_6 == 0 && piVar4[1] == 0) || ((piVar4[6] & 1U) == 0)) break;
      local_6 = *(int **)local_6;
    }
    if (((int *)param_3)[2] != 0 || ((int *)param_3)[3] != 0) {
      iVar2 = *local_6;
      piVar3 = *(int **)((int *)param_3 + 2);
      ((int *)piVar3)[1] = piVar4[1];
      *piVar3 = iVar2;
    }
    if (*local_6 != 0 || piVar4[1] != 0) {
      iVar2 = ((int *)param_3)[2];
      uVar9 = (undefined2)((ulong)*(undefined4 *)local_6 >> 0x10);
      iVar5 = (int)*(undefined4 *)local_6;
      *(int *)(iVar5 + 6) = ((int *)param_3)[3];
      *(int *)(iVar5 + 4) = iVar2;
    }
    uVar9 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    uVar10 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar6 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
    if ((puVar6[1] == param_3._2_2_) && ((int *)*puVar6 == (int *)param_3)) {
      iVar2 = *local_6;
      piVar7 = (int *)((int)DAT_50ac_0012 +
                      *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
      piVar7[1] = piVar4[1];
      *piVar7 = iVar2;
      if (*local_6 == 0 && piVar4[1] == 0) {
        *(undefined2 *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) = 0;
      }
    }
    piVar4[1] = 0;
    *local_6 = 0;
    ((int *)param_3)[3] = 0;
    ((int *)param_3)[2] = 0;
    FUN_437f_0767((int *)param_3,param_3._2_2_,0x4fe3);
    pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
  }
  return 1;
}

