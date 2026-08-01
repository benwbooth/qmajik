/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_2451 at 354c:2451
 * Census entries: 2D5C:2451
 */


undefined2 __cdecl16far FUN_354c_2451(void)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  int in_DX;
  undefined2 uVar4;
  undefined2 unaff_SS;
  undefined4 local_12;
  uint *local_e;
  uint *local_a;
  uint local_6;
  uint local_4;
  
  iVar2 = FUN_174e_0573(10,0x4fe3);
  piVar3 = (int *)FUN_1f48_0c1d(7,0xffff,0xffff,iVar2 + 0x14);
  local_12 = (int *)CONCAT22(in_DX,piVar3);
  if (piVar3 == (int *)0x0 && in_DX == 0) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x53d,0x5f81);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  uVar4 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
  iVar2 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                        *(undefined1 *)((int)DAT_5057_0135 + 0x2c));
  if (iVar2 != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x554,0x5f81);
  }
  _local_e = (uint *)CONCAT22(unaff_SS,&local_6);
  _local_a = (uint *)CONCAT22(unaff_SS,&local_4);
  *_local_e = (uint)*(byte *)((int)DAT_5057_0135 + 0x2b);
  *_local_a = (uint)*(byte *)((int)DAT_5057_0135 + 0x2c);
  FUN_1f48_06a3(&local_6,unaff_SS,&local_4,unaff_SS);
  FUN_3f51_41f9(piVar3,in_DX,1);
  iVar2 = FUN_3bd6_2237(piVar3,in_DX);
  piVar3[0x12] = iVar2 + DAT_5057_011e;
  if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
    iVar2 = FUN_3bd6_2237((int)DAT_5057_0135,DAT_5057_0135._2_2_);
    piVar1 = (int *)((int)DAT_5057_0135 + 0x24);
    *piVar1 = *piVar1 + iVar2;
  }
  FUN_1af5_1f73(*_local_e,*_local_a,piVar3,in_DX);
  iVar2 = (int)(int *)DAT_5057_013f;
  piVar3[1] = DAT_5057_013f._2_2_;
  *local_12 = iVar2;
  if ((int *)DAT_5057_013f != (int *)0x0 || DAT_5057_013f._2_2_ != 0) {
    uVar4 = (undefined2)((ulong)*(undefined4 *)local_12 >> 0x10);
    iVar2 = (int)*(undefined4 *)local_12;
    *(int *)(iVar2 + 6) = in_DX;
    *(undefined2 *)(iVar2 + 4) = piVar3;
  }
  DAT_5057_013f._2_2_ = in_DX;
  DAT_5057_013f._0_2_ = piVar3;
  return 1;
}

