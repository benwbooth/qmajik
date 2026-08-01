/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_1738 at 354c:1738
 * Census entries: 2D5C:1738
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_354c_1738(undefined4 param_1)

{
  byte *pbVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 unaff_SS;
  uint *local_e;
  uint *local_a;
  uint local_6;
  uint local_4;
  
  iVar6 = (int)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  uVar2 = (uint)*(byte *)(iVar5 + 0x2b);
  uVar3 = (uint)*(byte *)(iVar5 + 0x2c);
  uVar7 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
  if (((int)(*(byte *)((int)DAT_5057_0135 + 0x2b) - uVar2) < 2) ||
     ((int)(*(byte *)((int)DAT_5057_0135 + 0x2c) - uVar3) < 2)) {
    uVar7 = 0;
  }
  else {
    FUN_4625_1249(0xd,0x4fe3);
    FUN_1af5_107b(iVar5,iVar6);
    if ((DAT_5057_0145 == iVar6) && (DAT_5057_0143 == iVar5)) {
      FUN_1000_11c6(((uVar2 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((uVar3 - DAT_5057_0116) + 1) * DAT_6194_09a3);
      DAT_5057_0060 = FUN_1d01_0eef(uVar2,uVar3);
      FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x3c6,0x5f81);
    }
    pbVar1 = (byte *)((int)DAT_5057_013b + uVar2 * 100 + uVar3 * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    _local_e = (uint *)CONCAT22(unaff_SS,&local_6);
    _local_a = (uint *)CONCAT22(unaff_SS,&local_4);
    *_local_e = (uint)*(byte *)((int)DAT_5057_0135 + 0x2b);
    *_local_a = (uint)*(byte *)((int)DAT_5057_0135 + 0x2c);
    FUN_1f48_06a3(&local_6,unaff_SS,&local_4,unaff_SS);
    FUN_1af5_1f73(*_local_e,*_local_a,iVar5,iVar6);
    if ((DAT_5057_0145 == iVar6) && (DAT_5057_0143 == iVar5)) {
      iVar4 = FUN_141d_19e1(DAT_5057_0143,DAT_5057_0145);
      if (iVar4 == 0) {
        uVar7 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        iVar4 = (int)_DAT_5057_0143;
        FUN_141d_153a(*(undefined1 *)(iVar4 + 0x2b),*(undefined1 *)(iVar4 + 0x2c),0,4,
                      *(undefined1 *)(iVar4 + 0x2e));
      }
      FUN_2de8_2d71(iVar5,iVar6);
    }
    uVar7 = 1;
  }
  return uVar7;
}

