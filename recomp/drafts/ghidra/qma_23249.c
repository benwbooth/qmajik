/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1719 at 31b3:1719
 * Census entries: 29C3:1719
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_1719(void)

{
  int *piVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  char *pcVar7;
  undefined2 uVar8;
  
  if ((((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) &&
      (iVar5 = DAT_5057_0135._2_2_,
      iVar4 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                            *(undefined1 *)(DAT_5057_0143 + 0x2c),
                            *(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                            *(undefined1 *)((int)DAT_5057_0135 + 0x2c),0x4fe3),
      iVar5 != 0 || iVar4 != 0)) &&
     ((uVar8 = (undefined2)((ulong)DAT_5057_0135 >> 0x10),
      uVar3 = *(undefined4 *)((int)DAT_5057_0135 + 0x14),
      pcVar7 = (char *)s_broad_sword_50ae_43a2 + 5,
      uVar2 = *(undefined4 *)((int)DAT_5057_0135 + 0x14),
      *(int *)((int)uVar3 + 0x10) < *(int *)((int)uVar2 + 0xe) &&
      (iVar5 = FUN_174e_0573(10), iVar5 < 6)))) {
    uVar8 = FUN_1f48_005f((int)DAT_5057_0135,DAT_5057_0135._2_2_);
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3b6,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar8,pcVar7);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3be,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  if (((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) &&
     ((*(int *)((int)*(undefined4 *)((int)DAT_5057_0135 + 0x14) + 0x10) <
       *(int *)((int)*(undefined4 *)((int)DAT_5057_0135 + 0x14) + 0xe) &&
      (iVar5 = FUN_174e_0573(10), iVar5 < 6)))) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x3cb,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  uVar8 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
  uVar3 = *(undefined4 *)((int)DAT_5057_0135 + 0x14);
  piVar1 = (int *)((int)uVar3 + 0x10);
  *piVar1 = *piVar1 + *(byte *)((int)DAT_5057_0135 + 0x28) / 10 + 1;
  uVar8 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
  iVar5 = (int)DAT_5057_0135;
  if (*(int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10) <
      *(int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0xe)) {
    uVar6 = *(undefined2 *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10);
  }
  else {
    uVar6 = *(undefined2 *)((int)*(undefined4 *)(iVar5 + 0x14) + 0xe);
  }
  *(undefined2 *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10) = uVar6;
  return 0;
}

