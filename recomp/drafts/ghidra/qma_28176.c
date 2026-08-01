/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_2cb6 at 354c:2cb6
 * Census entries: 2D5C:2CB6
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_354c_2cb6(undefined4 param_1)

{
  byte *pbVar1;
  undefined1 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  int in_DX;
  undefined2 uVar6;
  
  uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
  iVar3 = FUN_141d_2648(*(undefined2 *)((int)_DAT_5057_0143 + 8),
                        *(undefined2 *)((int)_DAT_5057_0143 + 10),0x8a,0x4fe3);
  if (in_DX != 0 || iVar3 != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x6d8,0x5f81);
  }
  FUN_4625_1249(0xd);
  FUN_44f9_0b66(DAT_5057_0143,DAT_5057_0145);
  uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
  uVar4 = (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b);
  uVar5 = (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c);
  FUN_44f9_0c17();
  uVar2 = FUN_1d01_0eef(uVar4,uVar5);
  *(undefined1 *)((int)DAT_5057_013b + uVar4 * 100 + uVar5 * 2) = uVar2;
  pbVar1 = (byte *)((int)DAT_5057_013b + uVar4 * 100 + uVar5 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  iVar3 = FUN_141d_1a33(uVar4,uVar5);
  if (iVar3 != 0) {
    FUN_1000_11c6(((uVar4 - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((uVar5 - DAT_5057_0116) + 1) * DAT_6194_09a3);
    FUN_1000_16bc(((uVar4 - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((uVar5 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
    DAT_5057_0060 = uVar2;
    FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
  }
  FUN_44f9_0cc2(0,0);
  iVar3 = FUN_141d_19e1(DAT_5057_0143,DAT_5057_0145);
  if (iVar3 == 0) {
    uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar3 = (int)_DAT_5057_0143;
    FUN_141d_153a(*(undefined1 *)(iVar3 + 0x2b),*(undefined1 *)(iVar3 + 0x2c),0,4,
                  *(undefined1 *)(iVar3 + 0x2e));
  }
  FUN_2de8_2d71(DAT_5057_0143,DAT_5057_0145);
  iVar3 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar3;
  return 1;
}

