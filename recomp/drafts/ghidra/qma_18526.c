/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_1316 at 2721:1316
 * Census entries: 1F31:1316
 */


undefined2 __cdecl16far FUN_2721_1316(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  int in_DX;
  char *pcVar5;
  char *pcVar6;
  int iVar7;
  int iVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  char *pcVar11;
  
  uVar10 = 0x4fe3;
  FUN_4625_1249(0,0x4fe3);
  uVar9 = (undefined2)((ulong)param_2 >> 0x10);
  iVar7 = (int)param_2;
  iVar2 = FUN_141d_2648(*(undefined2 *)(iVar7 + 0x14),*(undefined2 *)(iVar7 + 0x16),0x53);
  if (iVar2 == 0 && in_DX == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x36d,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
  }
  FUN_141d_2ce5(iVar7,uVar9,iVar2,in_DX);
  iVar2 = FUN_141d_2597(iVar7,uVar9,0x54,0,1,0,0);
  iVar8 = (uint)*(byte *)(iVar7 + 0x13) * 4;
  if (((((char *)*(int *)(iVar8 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
       (*(int *)(iVar8 + 0x4187) + (uint)*(byte *)(iVar7 + 0x12) * 0xb == 0x4103)) ||
      ((iVar8 = (uint)*(byte *)(iVar7 + 0x13) * 4,
       (char *)*(int *)(iVar8 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8 &&
       (*(int *)(iVar8 + 0x4187) + (uint)*(byte *)(iVar7 + 0x12) * 0xb == 0x410e)))) ||
     ((iVar8 = (uint)*(byte *)(iVar7 + 0x13) * 4,
      (char *)*(int *)(iVar8 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8 &&
      (*(int *)(iVar8 + 0x4187) + (uint)*(byte *)(iVar7 + 0x12) * 0xb == 0x40f8)))) {
    pcVar5 = (char *)s_long_knife_50ae_43f6 + 8;
    *(undefined2 *)(iVar2 + 0xc) = 1;
    iVar8 = FUN_31b3_00f9(0x54,0,1,0x3ed,0x79);
    pcVar11 = pcVar5;
    FUN_31b3_01cb(iVar2,in_DX,iVar8,pcVar5);
    *(undefined2 *)(iVar8 + 0xc) = 1;
    uVar3 = FUN_31b3_00f9(0x45c,0,1,0,0);
    pcVar6 = pcVar5;
    FUN_31b3_01cb(iVar8,pcVar11,uVar3,pcVar5);
    uVar4 = FUN_31b3_00f9(0x91,0,0xce,0x413,0);
    FUN_31b3_01cb(uVar3,pcVar5,uVar4,pcVar6,uVar10,uVar4,pcVar6);
    pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)(iVar7 + 0xd) * 100 +
                      (uint)*(byte *)(iVar7 + 0xe) * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
  }
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    iVar2 = DAT_5057_0145;
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x371,
                  (char *)s_sparkling_fountain_50ae_4ee9 + 8);
    uVar9 = FUN_1d01_05e5(iVar7,uVar9);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar9,iVar2);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  iVar2 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar2;
  return 0;
}

