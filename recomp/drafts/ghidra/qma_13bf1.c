/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_1441 at 227b:1441
 * Census entries: 1A8B:1441
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_227b_1441(undefined4 param_1,int param_2)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  char *in_DX;
  char *pcVar6;
  int iVar7;
  int *piVar8;
  char *pcVar9;
  undefined2 uVar10;
  int local_8;
  uint local_6;
  uint local_4;
  
  uVar10 = 0x4fe3;
  pcVar9 = (char *)((ulong)param_1 >> 0x10);
  iVar7 = (int)param_1;
  uVar4 = (uint)*(byte *)(iVar7 + 0x2c);
  uVar5 = (uint)*(byte *)(iVar7 + 0x2b);
  local_6 = uVar5;
  local_4 = uVar4;
  for (local_8 = 0; local_8 < 4; local_8 = local_8 + 1) {
    iVar2 = FUN_1af5_1b6a(uVar5,uVar4,uVar10);
    if (iVar2 != 0) {
      in_DX = DAT_5057_0145;
      local_6 = uVar5;
      local_4 = uVar4;
      if (((((DAT_5057_0145 != pcVar9) || (DAT_5057_0143 != iVar7)) &&
           (*(int *)(iVar7 + 0x10) != 0 || *(int *)(iVar7 + 0x12) != 0)) &&
          ((uVar3 = *(byte *)((int)*(undefined4 *)(iVar7 + 0x10) + 0x2b) - uVar5,
           in_DX = (char *)((int)uVar3 >> 0xf), (int)((uVar3 ^ (uint)in_DX) - (int)in_DX) < 2 &&
           (uVar3 = *(byte *)((int)*(undefined4 *)(iVar7 + 0x10) + 0x2c) - uVar4,
           in_DX = (char *)((int)uVar3 >> 0xf), (int)((uVar3 ^ (uint)in_DX) - (int)in_DX) < 2)))) &&
         (iVar2 = FUN_174e_0573(0x14), iVar2 < 0xb)) break;
    }
    uVar4 = *(int *)(param_2 * 2 + 0x10) + uVar4;
    uVar5 = *(int *)(param_2 * 2 + 0x24) + uVar5;
    iVar2 = FUN_1af5_1cb6(uVar5,uVar4);
    if (iVar2 == 0) {
      pcVar6 = (char *)s_broad_sword_50ae_43a2 + 5;
      if (*(int *)((int)DAT_5057_0108 + uVar5 * 400 + uVar4 * 8 + 6) != 3) {
LAB_227b_1561:
        if (local_8 == 0) {
          if ((DAT_5057_0145 != pcVar9) || (pcVar6 = DAT_5057_0145, DAT_5057_0143 != iVar7)) {
            return 0;
          }
        }
        iVar2 = FUN_174e_0573(0x14);
        if ((iVar2 < 0xb) &&
           (uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10),
           iVar2 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                                 *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                                 *(undefined1 *)(iVar7 + 0x2b),*(undefined1 *)(iVar7 + 0x2c)),
           pcVar6 != (char *)0x0 || iVar2 != 0)) {
          FUN_4625_1249(10);
        }
        FUN_1af5_107b(iVar7,pcVar9);
        FUN_1af5_0528(local_6,local_4,iVar7,pcVar9);
        iVar2 = FUN_3bd6_2237(iVar7,pcVar9);
        *(int *)(iVar7 + 0x24) = *(int *)(iVar7 + 0x24) + iVar2;
        if (DAT_5057_0145 != pcVar9) {
          return 1;
        }
        if (DAT_5057_0143 != iVar7) {
          return 1;
        }
        uVar10 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
        piVar8 = (int *)((int)DAT_50ac_000a +
                        *(int *)((int)DAT_5057_0108 + uVar5 * 400 + uVar4 * 8) * 4);
        iVar7 = piVar8[1];
        iVar2 = *piVar8;
        if (iVar7 == 0 && iVar2 == 0) {
          return 1;
        }
        FUN_1d01_01b6(iVar2,iVar7,1,0);
        return 1;
      }
      uVar3 = FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),0x87);
      in_DX = (char *)((uint)pcVar6 | uVar3);
      pcVar6 = (char *)0x0;
      if (in_DX == (char *)0x0) goto LAB_227b_1561;
    }
  }
  iVar2 = FUN_1af5_1b6a(uVar5,uVar4,uVar10);
  if (iVar2 == 0) {
    uVar5 = local_6;
    uVar4 = local_4;
  }
  FUN_1af5_107b(iVar7,pcVar9);
  FUN_1af5_0528(uVar5,uVar4,iVar7,pcVar9);
  iVar2 = FUN_174e_0573(0x14);
  if ((iVar2 < 0xb) &&
     (uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10),
     iVar2 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                           *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar7 + 0x2b)
                           ,*(undefined1 *)(iVar7 + 0x2c)), in_DX != (char *)0x0 || iVar2 != 0)) {
    FUN_4625_1249(10);
  }
  if ((DAT_5057_0145 == pcVar9) && (DAT_5057_0143 == iVar7)) {
    uVar10 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    piVar8 = (int *)((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + uVar5 * 400 + uVar4 * 8) * 4
                    );
    iVar2 = piVar8[1];
    iVar1 = *piVar8;
    if (iVar2 != 0 || iVar1 != 0) {
      FUN_1d01_01b6(iVar1,iVar2,1,0);
    }
  }
  iVar2 = FUN_3bd6_2237(iVar7,pcVar9);
  *(int *)(iVar7 + 0x24) = *(int *)(iVar7 + 0x24) + iVar2;
  return 1;
}

