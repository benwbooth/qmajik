/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_196f at 354c:196f
 * Census entries: 2D5C:196F
 */


undefined2 __cdecl16far FUN_354c_196f(void)

{
  byte *pbVar1;
  int *piVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 in_DX;
  
  if ((*(char *)((int)DAT_5057_0135 + 0x2e) == 'b') || (iVar3 = FUN_174e_0573(10,0x4fe3), iVar3 < 6)
     ) {
    uVar4 = 0;
  }
  else {
    *(undefined1 *)((int)DAT_5057_0135 + 0x2e) = 0x62;
    uVar4 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
    iVar3 = FUN_141d_1a33(*(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                          *(undefined1 *)((int)DAT_5057_0135 + 0x2c));
    if ((iVar3 != 0) &&
       (uVar4 = (undefined2)((ulong)DAT_5057_0135 >> 0x10),
       iVar3 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                             *(undefined1 *)((int)DAT_5057_0135 + 0x2c)), iVar3 != 0)) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3d3,0x5f81);
      uVar4 = FUN_1f48_005f((undefined2)DAT_5057_0135,DAT_5057_0135._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar4,in_DX);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3d8,0x5f81);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    uVar4 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
    pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)DAT_5057_0135 + 0x2b) * 100 +
                      (uint)*(byte *)((int)DAT_5057_0135 + 0x2c) * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    iVar3 = FUN_3bd6_2237((undefined2)DAT_5057_0135,DAT_5057_0135._2_2_);
    piVar2 = (int *)((int)DAT_5057_0135 + 0x24);
    *piVar2 = *piVar2 + iVar3;
    uVar4 = 1;
  }
  return uVar4;
}

