/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2ce5 at 141d:2ce5
 * Census entries: 0C2D:2CE5
 */


undefined2 __cdecl16far FUN_141d_2ce5(undefined4 param_1,int *param_2)

{
  int iVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  undefined2 uVar5;
  int iVar6;
  
  if (((int)param_1 == 0 && param_1._2_2_ == 0) || (*(int *)((int)param_1 + 0x10) == 0x80)) {
LAB_141d_2d1a:
    uVar5 = 1;
  }
  else {
    piVar3 = (int *)param_2;
    iVar4 = param_2._2_2_;
    if ((int *)param_2 != (int *)0x0 || param_2._2_2_ != 0) {
      if (((int *)param_2)[6] == 0x80) goto LAB_141d_2d1a;
      while( true ) {
        if (((int *)param_2 == (int *)0x0 && param_2._2_2_ == 0) ||
           ((((int *)param_2)[6] & 1U) == 0)) break;
        param_2 = *(int **)param_2;
      }
      if (piVar3[2] != 0 || piVar3[3] != 0) {
        iVar1 = *param_2;
        piVar2 = *(int **)(piVar3 + 2);
        ((int *)piVar2)[1] = ((int *)param_2)[1];
        *piVar2 = iVar1;
      }
      if (*param_2 != 0 || ((int *)param_2)[1] != 0) {
        iVar1 = piVar3[2];
        uVar5 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
        iVar6 = (int)*(undefined4 *)param_2;
        *(int *)(iVar6 + 6) = piVar3[3];
        *(int *)(iVar6 + 4) = iVar1;
      }
      if ((*(int *)((int)param_1 + 0x16) == iVar4) &&
         ((int *)*(undefined2 *)((int)param_1 + 0x14) == piVar3)) {
        iVar1 = *param_2;
        *(int *)((int)param_1 + 0x16) = ((int *)param_2)[1];
        *(int *)((int)param_1 + 0x14) = iVar1;
      }
      ((int *)param_2)[1] = 0;
      *param_2 = 0;
      piVar3[3] = 0;
      piVar3[2] = 0;
      FUN_437f_0767(piVar3,iVar4,0x4fe3);
    }
    uVar5 = 0;
  }
  return uVar5;
}

