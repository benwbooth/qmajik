/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_2186 at 4625:2186
 * Census entries: 3E35:2186
 */


undefined2 __cdecl16far FUN_4625_2186(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int local_8;
  undefined2 local_6;
  undefined2 local_4;
  
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa11,0x6194,0x134,0x6194
                ,0x4fe3);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd34,0x6194);
  iVar1 = FUN_4cbd_0050(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8104,0x180);
  if (iVar1 == -1) {
    FUN_1000_17ec(0,0,0);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd38,0x6194);
    FUN_1000_20d0(1,1,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    FUN_141d_3114();
    FUN_1000_0ff9();
    FUN_1000_0fcb();
    FUN_4c30_0016(0);
  }
  iVar6 = 0;
  do {
    if (0x45 < iVar6) {
LAB_4625_235f:
      FUN_4d45_0003(iVar1);
      return 0;
    }
    for (iVar5 = 0; iVar5 < 3; iVar5 = iVar5 + 1) {
      iVar2 = FUN_4d54_0008(iVar1,&local_8);
      if (iVar2 == 0) goto LAB_4625_235f;
      *(int *)(iVar6 * 0x1e + iVar5 * 10 + 0x139) = local_8;
      if (local_8 != 0) {
        FUN_4d54_0008(iVar1,&local_6);
        *(undefined2 *)(iVar6 * 0x1e + iVar5 * 10 + 0x13b) = local_6;
        FUN_4d54_0008(iVar1,&local_4);
        *(undefined2 *)(iVar6 * 0x1e + iVar5 * 10 + 0x13d) = local_4;
        iVar3 = local_8 >> 0xf;
        iVar2 = FUN_4c39_022d(local_8,iVar3);
        iVar4 = iVar6 * 0x1e + iVar5 * 10;
        *(int *)(iVar4 + 0x141) = iVar3;
        *(int *)(iVar4 + 0x13f) = iVar2;
        if (iVar3 == 0 && iVar2 == 0) {
          FUN_4dcc_0007(0xd48,0x6194);
          FUN_4c30_0016(1);
        }
        iVar2 = iVar6 * 0x1e + iVar5 * 10;
        FUN_4d54_0008(iVar1,*(undefined2 *)(iVar2 + 0x13f),*(undefined2 *)(iVar2 + 0x141),local_8);
      }
      if (DAT_6194_0971 == 0) break;
    }
    iVar6 = iVar6 + 1;
  } while( true );
}

