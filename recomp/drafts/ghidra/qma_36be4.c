/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_0994 at 4625:0994
 * Census entries: 3E35:0994
 */


undefined2 __cdecl16far
FUN_4625_0994(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4)

{
  undefined2 uVar1;
  int iVar2;
  int iVar3;
  undefined2 in_DX;
  int iVar4;
  
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xadd,0x6194,param_1,
                param_2,0x4fe3);
  if (DAT_6194_0971 == 1) {
    uVar1 = FUN_1000_123f(0xa7b,0x6194);
    iVar2 = FUN_2bbc_152b(uVar1,in_DX);
    if (iVar2 == 0) {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xae1,0x6194);
    }
    else {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa24,0x6194);
    }
  }
  else if (DAT_6194_0971 == 2) {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa14,0x6194);
  }
  else {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xae5,0x6194);
  }
  iVar2 = FUN_4cbd_0050(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8004);
  if (iVar2 != -1) {
    uVar1 = FUN_4e8d_0006(iVar2);
    iVar4 = 0;
    iVar3 = FUN_4c39_022d(uVar1,0);
    if (iVar4 != 0 || iVar3 != 0) {
      FUN_4d54_0008(iVar2,iVar3,iVar4,uVar1);
      FUN_1000_16bc(param_3,param_4,iVar3,iVar4,0);
      FUN_4d45_0003(iVar2);
      FUN_4e4f_038c(iVar3,iVar4);
    }
  }
  return 0;
}

