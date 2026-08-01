/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1f23 at 31b3:1f23
 * Census entries: 29C3:1F23
 */


undefined2 __cdecl16far FUN_31b3_1f23(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 uVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  int iVar6;
  uint uVar7;
  undefined2 uVar8;
  
  uVar8 = (undefined2)((ulong)param_2 >> 0x10);
  iVar6 = (int)param_2;
  uVar7 = *(uint *)(iVar6 + 8) & 0x7fff;
  uVar4 = (undefined2)((ulong)uVar7 * 0x21 >> 0x10);
  iVar1 = FUN_1d01_117a((int)param_1,param_1._2_2_,
                        *(undefined2 *)((int)((ulong)uVar7 * 0x21) + 0x15),0,
                        (*(int *)(iVar6 + 0x12) / 10 + 1) * 0x19,0x3f0,0x6c,0x4fe3);
  *(undefined2 *)(iVar1 + 0xc) = 1;
  uVar5 = (undefined2)((ulong)uVar7 * 0x21 >> 0x10);
  uVar2 = FUN_31b3_00f9(*(undefined2 *)((int)((ulong)uVar7 * 0x21) + 0x15),0,
                        (*(int *)(iVar6 + 0x12) / 10 + 1) * 0x19,0x3ee,0x6d);
  FUN_31b3_01cb(iVar1,uVar4,uVar2,uVar5);
  iVar3 = FUN_141d_1a33(*(undefined1 *)((int)param_1 + 0xd),*(undefined1 *)((int)param_1 + 0xe));
  if (iVar3 != 0) {
    iVar3 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0xd),
                          *(undefined1 *)((int)param_1 + 0xe));
    if (iVar3 != 0) {
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x462,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(uVar7 * 0x21 + 0x1b),*(undefined2 *)(uVar7 * 0x21 + 0x1d));
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  FUN_2de8_35de((int)param_1,param_1._2_2_,iVar1,uVar4);
  FUN_141d_26de(0,0,0,(int)param_1,param_1._2_2_,iVar1,uVar4,
                *(int *)(uVar7 * 0x21 + 0x19) + *(int *)(iVar6 + 0x12) * 200,0x92,0);
  return 0;
}

