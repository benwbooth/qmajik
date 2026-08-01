/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_0654 at 4625:0654
 * Census entries: 3E35:0654
 */


int * __cdecl16far FUN_4625_0654(int *param_1,undefined4 param_2)

{
  byte *pbVar1;
  undefined4 *puVar2;
  undefined2 uVar3;
  int iVar4;
  uint uVar5;
  undefined2 uVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  uint unaff_SI;
  int unaff_DI;
  int unaff_ES;
  uint uVar10;
  undefined4 uVar11;
  undefined4 *puVar12;
  
  puVar12 = (undefined4 *)CONCAT22(unaff_SI,(undefined4 *)0x4fe3);
  if (DAT_6194_001a == 0) {
    return (int *)0x0;
  }
  if ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 1 <= (int *)param_1) {
    return (int *)0x0;
  }
  iVar9 = (int)(int *)param_1 * 2;
  uVar10 = 0x4000;
  switch((int *)param_1) {
  case (int *)0x0:
    FUN_2bbc_14ca(6,(int *)param_1);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(unaff_SI * 0x21 + 0x1b),*(undefined2 *)(unaff_SI * 0x21 + 0x1d));
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  case (int *)0x1:
    return (int *)param_1;
  case (int *)0x2:
    iVar9 = (int)(int *)param_1 + (uint)*(byte *)(iVar9 + 1);
    iVar7 = 0x4fe3;
    uVar3 = (undefined2)((ulong)param_2 >> 0x10);
    iVar8 = 0x4fe3;
    if (DAT_6341_0026 != 0) {
      uVar10 = 0x4f9c;
      iVar4 = FUN_4f9c_022f((char *)s_you_are_poisoned_5f0f_058c + 2 + *param_1,0,unaff_DI,
                            *(undefined1 *)((int)param_2 + 1));
      iVar8 = iVar7;
      if (iVar4 != 0) {
        iVar9 = iVar9 + -1;
      }
    }
    iVar9 = iVar9 >> 0xf;
    uVar5 = FUN_1000_3f66();
    iVar7 = 0;
    iVar9 = FUN_1000_3f66(iVar8 + iVar9 + (uint)CARRY2(uVar10,uVar5));
    return (int *)(iVar7 + iVar9 + (uint)*(byte *)((int)param_2 + 3));
  case (int *)0x3:
    do {
    } while ((int)(int *)param_1 < 0 || iVar9 == 0);
    while( true ) {
      uVar3 = (undefined2)((ulong)puVar12 >> 0x10);
      FUN_44f9_11a4();
      FUN_1af5_107b();
      FUN_44f9_1146();
      FUN_44f9_0764(0x131,(char *)s_broad_sword_50ae_43a2 + 5,0x1a4,0x6194,uVar3);
      uVar11 = *(undefined4 *)(unaff_SI * 4 + 0x1a8);
      puVar2 = (undefined4 *)((ulong)uVar11 >> 0x10);
      unaff_SI = unaff_SI + 1;
      if ((int)uVar11 == 0 && puVar2 == (undefined4 *)0x0) break;
      puVar12 = (undefined4 *)CONCAT22(puVar2,puVar2);
    }
    return (int *)0x0;
  case (int *)0x4:
    do {
      iVar8 = (int)DAT_5057_013b + (uint)*(byte *)(iVar9 + 0x2b) * 100;
      pbVar1 = (byte *)(iVar8 + (uint)*(byte *)((undefined4 *)puVar12 + 0xb) * 2 + 1);
      *pbVar1 = *pbVar1 | 1;
      puVar12 = (undefined4 *)*puVar12;
      iVar9 = (int)puVar12;
      unaff_ES = (int)((ulong)puVar12 >> 0x10);
    } while (iVar9 != 0 || unaff_ES != 0);
    if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x400) != 0) {
      iVar8 = 0x365;
      FUN_141d_29e4();
    }
  }
  uVar6 = (undefined2)((ulong)unaff_SI * 0x21 >> 0x10);
  iVar9 = *(int *)((int)((ulong)unaff_SI * 0x21) + 0x15);
  iVar8 = *(int *)(iVar8 + 10);
  uVar3 = FUN_141d_2648();
  uVar11 = CONCAT22(uVar6,uVar3);
  while( true ) {
    iVar7 = (int)uVar11;
    iVar4 = (int)((ulong)uVar11 >> 0x10);
    if (iVar7 == 0 && iVar4 == 0) {
      return (int *)0x0;
    }
    if ((*(uint *)(unaff_SI * 0x21 + 9) & 2) != 0) break;
    if (*(int *)(iVar7 + 0x12) == unaff_DI) goto LAB_3f51_0f33;
    uVar6 = (undefined2)((ulong)unaff_SI * 0x21 >> 0x10);
    iVar9 = *(int *)((int)((ulong)unaff_SI * 0x21) + 0x15);
    iVar8 = *(int *)(iVar7 + 2);
    uVar3 = FUN_141d_2648();
    uVar11 = CONCAT22(uVar6,uVar3);
  }
  *(int *)(iVar7 + 0x12) = *(int *)(iVar7 + 0x12) - unaff_DI;
  if (*(int *)(iVar7 + 0x12) != 0) {
    if ((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar8)) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13f,0x6194);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(unaff_SI * 0x21 + 0x1b),*(undefined2 *)(unaff_SI * 0x21 + 0x1d))
      ;
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    goto LAB_3f51_0f9b;
  }
LAB_3f51_0f4c:
  iVar8 = (int)uVar11;
  FUN_141d_2a22(iVar8,(int)((ulong)uVar11 >> 0x10));
LAB_3f51_0f9b:
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x4000) != 0) {
    iVar7 = (int)((ulong)unaff_SI * 0x21 >> 0x10);
    uVar3 = *(undefined2 *)((int)((ulong)unaff_SI * 0x21) + 0x15);
    iVar8 = *(int *)(iVar8 + 10);
    iVar9 = FUN_141d_2648();
    if (iVar7 == 0 && iVar9 == 0) {
      *(byte *)(iVar8 + 0x2d) = *(byte *)(iVar8 + 0x2d) & ~*(byte *)(unaff_SI * 0x21 + 0x17);
    }
  }
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x8000) != 0) {
    iVar7 = (int)((ulong)unaff_SI * 0x21 >> 0x10);
    uVar3 = *(undefined2 *)((int)((ulong)unaff_SI * 0x21) + 0x15);
    iVar9 = *(int *)(iVar8 + 10);
    iVar8 = FUN_141d_2648();
    if (iVar7 == 0 && iVar8 == 0) {
      *(byte *)(iVar9 + 0x30) = *(byte *)(iVar9 + 0x30) & ~*(byte *)(unaff_SI * 0x21 + 0x17);
    }
  }
  return (int *)0x0;
LAB_3f51_0f33:
  while( true ) {
    uVar3 = (undefined2)((ulong)uVar11 >> 0x10);
    iVar9 = (int)uVar11;
    if ((*(int *)(iVar9 + 4) == 0 && *(int *)(iVar9 + 6) == 0) ||
       ((*(uint *)((int)*(undefined4 *)(iVar9 + 4) + 0xc) & 1) == 0)) break;
    uVar11 = *(undefined4 *)(iVar9 + 4);
  }
  goto LAB_3f51_0f4c;
}

