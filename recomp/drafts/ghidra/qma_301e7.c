/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_0cd7 at 3f51:0cd7
 * Census entries: 3761:0CD7
 */


/* WARNING: Type propagation algorithm not settling */

undefined2 __cdecl16far FUN_3f51_0cd7(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  undefined2 *puVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  int iVar11;
  undefined4 uStack_e;
  undefined4 *puStack_6;
  int iStack_4;
  
  uVar9 = (undefined2)((ulong)param_2 >> 0x10);
  iVar6 = (int)param_2;
  if (*(int *)(iVar6 + 0xc) == 0x80) {
    return 1;
  }
  uVar10 = (undefined2)((ulong)param_1 >> 0x10);
  uVar2 = *(undefined4 *)
           ((int)DAT_50ac_000e +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)param_1 + 0xd) * 400 +
                    (uint)*(byte *)((int)param_1 + 0xe) * 8 + 2) * 4);
  iVar11 = (int)((ulong)uVar2 >> 0x10);
  iVar7 = (int)uVar2;
  if (iVar7 == 0 && iVar11 == 0) {
    return 1;
  }
  if ((*(byte *)(iVar7 + 0x2d) & 0x80) != 0) {
    return 1;
  }
  uVar8 = *(uint *)(iVar6 + 8) & 0x7fff;
  iVar6 = *(int *)(iVar6 + 0x12);
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x40) != 0) {
    iVar6 = iVar6 / 10 + 1;
  }
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x20) != 0) {
    iVar6 = iVar6 << 2;
  }
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x80) != 0) {
    iVar6 = -iVar6;
  }
  puVar3 = DAT_5057_013f;
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x200) != 0) {
    while( true ) {
      puStack_6 = (undefined4 *)puVar3;
      iStack_4 = (int)((ulong)puVar3 >> 0x10);
      if (puStack_6 == (undefined4 *)0x0 && iStack_4 == 0) break;
      pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)puStack_6 + 0x2b) * 100 +
                        (uint)*(byte *)(puStack_6 + 0xb) * 2 + 1);
      *pbVar1 = *pbVar1 | 1;
      puVar3 = (undefined4 *)*puVar3;
    }
  }
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x400) != 0) {
    FUN_141d_29e4(0x4fe3);
  }
  uVar9 = (undefined2)((ulong)uVar8 * 0x21 >> 0x10);
  puVar4 = (undefined2 *)
           FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),
                         *(undefined2 *)((int)((ulong)uVar8 * 0x21) + 0x15));
  uStack_e = (undefined2 *)CONCAT22(uVar9,puVar4);
  while( true ) {
    if ((undefined2 *)uStack_e == (undefined2 *)0x0 && uStack_e._2_2_ == 0) {
      return 0;
    }
    if ((*(uint *)(uVar8 * 0x21 + 9) & 2) != 0) break;
    if (((undefined2 *)uStack_e)[9] == iVar6) goto LAB_3f51_0f33;
    uVar9 = (undefined2)((ulong)uVar8 * 0x21 >> 0x10);
    puVar4 = (undefined2 *)
             FUN_141d_2648(*uStack_e,((undefined2 *)uStack_e)[1],
                           *(undefined2 *)((int)((ulong)uVar8 * 0x21) + 0x15));
    uStack_e = (undefined2 *)CONCAT22(uVar9,puVar4);
  }
  ((undefined2 *)uStack_e)[9] = ((undefined2 *)uStack_e)[9] - iVar6;
  if (((undefined2 *)uStack_e)[9] != 0) {
    if ((DAT_5057_0145 == iVar11) && (DAT_5057_0143 == iVar7)) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13f,0x60d9);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(uVar8 * 0x21 + 0x1b),*(undefined2 *)(uVar8 * 0x21 + 0x1d));
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    goto LAB_3f51_0f9b;
  }
LAB_3f51_0f4c:
  FUN_141d_2a22(iVar7,iVar11,(undefined2 *)uStack_e,uStack_e._2_2_);
LAB_3f51_0f9b:
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x4000) != 0) {
    iVar5 = (int)((ulong)uVar8 * 0x21 >> 0x10);
    iVar6 = FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),
                          *(undefined2 *)((int)((ulong)uVar8 * 0x21) + 0x15));
    if (iVar5 == 0 && iVar6 == 0) {
      *(byte *)(iVar7 + 0x2d) = *(byte *)(iVar7 + 0x2d) & ~*(byte *)(uVar8 * 0x21 + 0x17);
    }
  }
  if ((*(uint *)(uVar8 * 0x21 + 9) & 0x8000) != 0) {
    iVar5 = (int)((ulong)uVar8 * 0x21 >> 0x10);
    iVar6 = FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),
                          *(undefined2 *)((int)((ulong)uVar8 * 0x21) + 0x15));
    if (iVar5 == 0 && iVar6 == 0) {
      *(byte *)(iVar7 + 0x30) = *(byte *)(iVar7 + 0x30) & ~*(byte *)(uVar8 * 0x21 + 0x17);
    }
  }
  return 0;
LAB_3f51_0f33:
  while( true ) {
    uVar9 = (undefined2)((ulong)uStack_e >> 0x10);
    puVar4 = (undefined2 *)uStack_e;
    if ((puVar4[2] == 0 && puVar4[3] == 0) ||
       ((*(uint *)((int)*(undefined4 *)(puVar4 + 2) + 0xc) & 1) == 0)) break;
    uStack_e = *(undefined2 **)(puVar4 + 2);
  }
  goto LAB_3f51_0f4c;
}

