/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2a22 at 141d:2a22
 * Census entries: 0C2D:2A22
 */


undefined2 __cdecl16far FUN_141d_2a22(undefined4 param_1,int *param_2)

{
  int iVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  
  iVar7 = (int)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  if ((*(byte *)(iVar5 + 0x2d) & 0x80) == 0) {
    piVar3 = (int *)param_2;
    iVar4 = param_2._2_2_;
    if (((int *)param_2 != (int *)0x0 || param_2._2_2_ != 0) && (((int *)param_2)[6] != 0x80)) {
      while( true ) {
        if ((int *)param_2 == (int *)0x0 && param_2._2_2_ == 0) break;
        if (((iVar7 == DAT_5057_0145) && (iVar5 == DAT_5057_0143)) && (((int *)param_2)[4] == 0x49))
        {
          if ((*(uint *)(((int *)param_2)[9] * 0x21 + 9) & 0x4000) != 0) {
            *(byte *)(iVar5 + 0x2d) =
                 *(byte *)(iVar5 + 0x2d) & ~*(byte *)(((int *)param_2)[9] * 0x21 + 0x17);
          }
          if ((*(uint *)(((int *)param_2)[9] * 0x21 + 9) & 0x8000) != 0) {
            *(byte *)(iVar5 + 0x30) =
                 *(byte *)(iVar5 + 0x30) & ~*(byte *)(((int *)param_2)[9] * 0x21 + 0x17);
          }
          if (*(int *)(((int *)param_2)[9] * 0x21 + 0x1b) != 0 ||
              *(int *)(((int *)param_2)[9] * 0x21 + 0x1d) != 0) {
            FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x465,
                          (char *)s_broad_sword_50ae_43a2 + 5,0x4fe3);
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                          *(undefined2 *)(((int *)param_2)[9] * 0x21 + 0x1b),
                          *(undefined2 *)(((int *)param_2)[9] * 0x21 + 0x1d));
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
          }
        }
        if ((((int *)param_2)[6] & 1U) == 0) break;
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
        uVar8 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
        iVar6 = (int)*(undefined4 *)param_2;
        *(int *)(iVar6 + 6) = piVar3[3];
        *(int *)(iVar6 + 4) = iVar1;
      }
      if ((*(int *)(iVar5 + 10) == iVar4) && ((int *)*(undefined2 *)(iVar5 + 8) == piVar3)) {
        iVar1 = *param_2;
        *(int *)(iVar5 + 10) = ((int *)param_2)[1];
        *(int *)(iVar5 + 8) = iVar1;
      }
      ((int *)param_2)[1] = 0;
      *param_2 = 0;
      piVar3[3] = 0;
      piVar3[2] = 0;
      FUN_437f_0767(piVar3,iVar4);
      if ((iVar7 == DAT_5057_0145) && (iVar5 == DAT_5057_0143)) {
        FUN_4874_000a(iVar5,iVar7);
      }
      return 0;
    }
  }
  return 1;
}

