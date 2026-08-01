/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_0b78 at 1af5:0b78
 * Census entries: 1305:0B78
 */


undefined2 __cdecl16far FUN_1af5_0b78(int *param_1,int param_2,int param_3)

{
  int iVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  undefined2 *puVar5;
  int *piVar6;
  int iVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined4 local_6;
  
  iVar7 = (int)((ulong)param_1 >> 0x10);
  piVar3 = (int *)param_1;
  local_6 = param_1;
  while (((int *)local_6 != (int *)0x0 || local_6._2_2_ != 0 && ((((int *)local_6)[6] & 1U) != 0)))
  {
    local_6 = *(int **)local_6;
  }
  if (piVar3[2] != 0 || piVar3[3] != 0) {
    iVar1 = *local_6;
    piVar2 = *(int **)(piVar3 + 2);
    ((int *)piVar2)[1] = ((int *)local_6)[1];
    *piVar2 = iVar1;
  }
  if (*local_6 != 0 || ((int *)local_6)[1] != 0) {
    iVar1 = piVar3[2];
    uVar8 = (undefined2)((ulong)*(undefined4 *)local_6 >> 0x10);
    iVar4 = (int)*(undefined4 *)local_6;
    *(int *)(iVar4 + 6) = piVar3[3];
    *(int *)(iVar4 + 4) = iVar1;
  }
  uVar8 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  uVar9 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
  puVar5 = (undefined2 *)
           ((int)DAT_50ac_0012 + *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) * 4)
  ;
  if ((puVar5[1] == iVar7) && ((int *)*puVar5 == piVar3)) {
    iVar1 = *local_6;
    piVar6 = (int *)((int)DAT_50ac_0012 +
                    *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) * 4);
    piVar6[1] = ((int *)local_6)[1];
    *piVar6 = iVar1;
    if (*local_6 == 0 && ((int *)local_6)[1] == 0) {
      *(undefined2 *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) = 0;
    }
  }
  ((int *)local_6)[1] = 0;
  *local_6 = 0;
  piVar3[3] = 0;
  piVar3[2] = 0;
  return 0;
}

