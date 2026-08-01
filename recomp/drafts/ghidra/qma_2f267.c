/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_3507 at 3bd6:3507
 * Census entries: 33E6:3507
 */


undefined2 __cdecl16far FUN_3bd6_3507(void)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 unaff_SS;
  uint *local_16;
  uint *local_12;
  uint local_e;
  uint local_c [3];
  int local_6;
  int iStack_4;
  
  _local_16 = (uint *)CONCAT22(unaff_SS,&local_e);
  _local_12 = (uint *)CONCAT22(unaff_SS,local_c);
  iVar3 = DAT_5057_0135._2_2_;
  if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x325,0x60a4);
  }
  if (*(int *)((int)DAT_5057_0135 + 0x10) != 0 || *(int *)((int)DAT_5057_0135 + 0x12) != 0) {
    *_local_16 = (uint)*(byte *)((int)*(undefined4 *)((int)DAT_5057_0135 + 0x10) + 0x2b);
    uVar2 = *(undefined4 *)((int)DAT_5057_0135 + 0x10);
    *_local_12 = (uint)*(byte *)((int)uVar2 + 0x2c);
    local_6 = FUN_1f48_0792(&local_e,unaff_SS,local_c,unaff_SS,0x4fe3);
    if (local_6 != 0 || iVar3 != 0) {
      local_e = (uint)*(byte *)(local_6 + 0xd);
      local_c[0] = (uint)*(byte *)(local_6 + 0xe);
      iStack_4 = iVar3;
      FUN_1af5_0cd1(local_6,iVar3);
      *(undefined1 *)(local_6 + 0xd) = (undefined1)local_e;
      *(undefined1 *)(local_6 + 0xe) = (undefined1)local_c[0];
      uVar4 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
      iVar3 = (int)DAT_5057_0135;
      FUN_3bd6_2453(iVar3,uVar4,local_6,iStack_4,
                    *(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x10) + 0x2b),
                    *(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x10) + 0x2c));
      iVar3 = FUN_3bd6_2237((int)DAT_5057_0135,DAT_5057_0135._2_2_);
      piVar1 = (int *)((int)DAT_5057_0135 + 0x24);
      *piVar1 = *piVar1 + iVar3;
      return 1;
    }
  }
  return 0;
}

