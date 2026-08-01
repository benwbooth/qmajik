/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_0fe7 at 2bbc:0fe7
 * Census entries: 23CC:0FE7
 */


/* WARNING: Type propagation algorithm not settling */

undefined2 __cdecl16far FUN_2bbc_0fe7(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  undefined2 uVar7;
  
  uVar7 = 0x4fe3;
  if (((int)param_2 != 0 || param_2._2_2_ != 0) && (0 < *(int *)((int)param_2 + 0x12))) {
    iVar1 = FUN_174e_0573(0x14,0x4fe3);
    if (8 < iVar1) {
      return 0;
    }
    *(int *)((int)param_2 + 0x12) = *(int *)((int)param_2 + 0x12) + -1;
  }
  iVar1 = (int)param_1;
  uVar6 = (uint)((ulong)param_1 >> 0x10);
  if (*(int *)((int)param_2 + 0x12) < 10) {
    *(int *)((int)*(undefined4 *)(iVar1 + 0x14) + 0x10) =
         *(int *)((int)*(undefined4 *)(iVar1 + 0x14) + 0x10) + -1;
    if (*(int *)((int)*(undefined4 *)(iVar1 + 0x14) + 0x10) < 0) {
      if ((DAT_5057_0145 == uVar6) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x1bd,(char *)s_yellow_fungus_50ae_4fa2 + 7);
      }
      if (((*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0) &&
          (*(uint *)(iVar1 + 0xe) == DAT_5057_0145)) && (*(int *)(iVar1 + 0xc) == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x1d1,(char *)s_yellow_fungus_50ae_4fa2 + 7);
      }
      FUN_1f48_1a4b(iVar1,uVar6);
      return 1;
    }
    if ((DAT_5057_0145 == uVar6) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(500,(char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
    if (((*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0) &&
        (*(uint *)(iVar1 + 0xe) == DAT_5057_0145)) && (*(int *)(iVar1 + 0xc) == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x20e,(char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
  }
  else if (*(int *)((int)param_2 + 0x12) < 0x28) {
    iVar3 = FUN_174e_0573(0x14,uVar7);
    if (10 < iVar3) {
      if ((DAT_5057_0145 == uVar6) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x235,(char *)s_yellow_fungus_50ae_4fa2 + 7);
      }
      if (((*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0) &&
          (*(uint *)(iVar1 + 0xe) == DAT_5057_0145)) && (*(int *)(iVar1 + 0xc) == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x246,(char *)s_yellow_fungus_50ae_4fa2 + 7);
      }
      iVar3 = FUN_174e_0573(0x14,uVar7);
      if (0xf < iVar3) {
        if ((DAT_5057_0145 == uVar6) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x264,(char *)s_yellow_fungus_50ae_4fa2 + 7);
        }
        uVar4 = DAT_5057_0145;
        if (*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0) {
          uVar4 = *(uint *)(iVar1 + 0xe);
          if ((uVar4 == DAT_5057_0145) && (*(int *)(iVar1 + 0xc) == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x27d,(char *)s_yellow_fungus_50ae_4fa2 + 7);
          }
        }
        uVar2 = FUN_141d_2648(*(undefined2 *)(iVar1 + 8),*(undefined2 *)(iVar1 + 10),0x81);
        uVar5 = uVar4 | uVar2;
        if (uVar5 == 0) {
          uVar2 = FUN_141d_2521(iVar1,uVar6,0x81,0,1,0x3fe,0x86,uVar7,uVar2,uVar4);
          uVar4 = uVar5;
        }
        FUN_141d_2521(iVar1,uVar6,0x81,0,0xffff,0x406,0,uVar7,uVar2,uVar4);
      }
    }
  }
  else if (*(int *)((int)param_2 + 0x12) < 0x3c) {
    iVar3 = FUN_174e_0573(0x14);
    if (0x10 < iVar3) {
      if ((DAT_5057_0145 == uVar6) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x2a3,(char *)s_yellow_fungus_50ae_4fa2 + 7);
      }
      if (((*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0) &&
          (*(uint *)(iVar1 + 0xe) == DAT_5057_0145)) && (*(int *)(iVar1 + 0xc) == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x2b7,(char *)s_yellow_fungus_50ae_4fa2 + 7);
      }
    }
  }
  else if ((*(int *)((int)param_2 + 0x12) < 100) && (iVar3 = FUN_174e_0573(0x14), 0x10 < iVar3)) {
    if ((DAT_5057_0145 == uVar6) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2d8,(char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
    if (((*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0) &&
        (*(uint *)(iVar1 + 0xe) == DAT_5057_0145)) && (*(int *)(iVar1 + 0xc) == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2e7,(char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
  }
  return 0;
}

