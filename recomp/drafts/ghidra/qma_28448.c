/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_0008 at 3844:0008
 * Census entries: 3054:0008
 */


undefined2 __cdecl16far FUN_3844_0008(undefined4 param_1)

{
  int *piVar1;
  char *pcVar2;
  undefined1 uVar3;
  undefined2 uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  undefined2 uVar10;
  
  uVar10 = 0x4fe3;
  uVar9 = (uint)((ulong)param_1 >> 0x10);
  iVar8 = (int)param_1;
  if ((*(byte *)(iVar8 + 0x2d) & 0x80) == 0) {
    uVar7 = DAT_5057_0145;
    if (((DAT_5057_0145 == uVar9) && (DAT_5057_0143 == iVar8)) &&
       (iVar6 = FUN_174e_0573(0x14,0x4fe3), iVar6 < 0xb)) {
      piVar1 = (int *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x10);
      *piVar1 = *piVar1 + *(byte *)((int)*(undefined4 *)(iVar8 + 0x14) + 8) / 6 + 1;
      if (*(int *)((int)*(undefined4 *)(iVar8 + 0x14) + 0xe) <
          *(int *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x10)) {
        uVar4 = *(undefined2 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0xe);
      }
      else {
        uVar4 = *(undefined2 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x10);
      }
      *(undefined2 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x10) = uVar4;
      FUN_4874_0143(iVar8,uVar9);
      uVar5 = (uint)*(byte *)((int)*(undefined4 *)(iVar8 + 0x14) + 9);
      uVar7 = uVar5 % 6;
      pcVar2 = (char *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x13);
      *pcVar2 = *pcVar2 + (char)((ulong)uVar5 / 6) + '\x01';
      if (*(byte *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x12) <
          *(byte *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x13)) {
        uVar3 = *(undefined1 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x12);
      }
      else {
        uVar3 = *(undefined1 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x13);
      }
      *(undefined1 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0x13) = uVar3;
      FUN_4874_03e8(iVar8,uVar9);
    }
    iVar6 = FUN_141d_2648(*(undefined2 *)(iVar8 + 8),*(undefined2 *)(iVar8 + 10),0x97);
    if (((uVar7 != 0 || iVar6 != 0) &&
        (FUN_141d_2a22(iVar8,uVar9,iVar6,uVar7,uVar10,iVar6), DAT_5057_0145 == uVar9)) &&
       (DAT_5057_0143 == iVar8)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x112,0x5ff0);
    }
    iVar6 = FUN_3bd6_2237(iVar8,uVar9);
    *(int *)(iVar8 + 0x24) = *(int *)(iVar8 + 0x24) + iVar6 * 2;
    if ((DAT_5057_0145 == uVar9) && (DAT_5057_0143 == iVar8)) {
      FUN_2de8_2d71(iVar8,uVar9);
    }
  }
  return 1;
}

