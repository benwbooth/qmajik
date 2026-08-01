/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_2adf at 3f51:2adf
 * Census entries: 3761:2ADF
 */


undefined2 __cdecl16far FUN_3f51_2adf(undefined2 param_1,undefined2 param_2,int param_3,int param_4)

{
  byte *pbVar1;
  int iVar2;
  char *pcVar3;
  undefined2 uVar4;
  
  uVar4 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_3 * 400 + param_4 * 8 + 6) == 3) {
    pcVar3 = (char *)s_broad_sword_50ae_43a2 + 5;
    *(undefined2 *)((int)DAT_5057_0108 + param_3 * 400 + param_4 * 8 + 6) = 2;
    iVar2 = FUN_174e_0573(10,0x4fe3);
    if (iVar2 < 4) {
      uVar4 = FUN_1d01_17b6(9,9,0xffff,1,0xffff,0xffff);
      FUN_1af5_1e4d(param_3,param_4,uVar4,pcVar3);
    }
    pbVar1 = (byte *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    if (((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) &&
       (iVar2 = FUN_141d_1128((int)DAT_5057_0135,DAT_5057_0135._2_2_,param_3,param_4), iVar2 != 0))
    {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x40e,0x60d9);
    }
  }
  return 0;
}

