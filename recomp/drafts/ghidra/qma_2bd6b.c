/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_000b at 3bd6:000b
 * Census entries: 33E6:000B
 */


undefined2 __cdecl16far FUN_3bd6_000b(undefined4 *param_1,int param_2,int param_3)

{
  uint uVar1;
  uint in_DX;
  uint uVar2;
  undefined4 *puVar3;
  int iVar4;
  undefined2 uVar5;
  undefined4 local_a;
  
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  puVar3 = (undefined4 *)param_1;
  if (*(int *)(puVar3 + 4) != 0x80) {
    if ((*(char *)((int)puVar3 + 0xd) != '\0') && (*(char *)((int)puVar3 + 0xe) != '\0')) {
      FUN_1af5_0cd1(puVar3,uVar5,0x4fe3);
    }
    if ((param_2 != 0 || param_3 != 0) &&
       (iVar4 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)puVar3 + 0xd),
                              *(undefined1 *)((int)puVar3 + 0xe)), iVar4 != 0)) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1a,0x60a4);
      uVar5 = FUN_1d01_05e5(puVar3,uVar5);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar5,in_DX);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1e,0x60a4);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    local_a = param_1;
    while( true ) {
      if ((undefined4 *)local_a == (undefined4 *)0x0 && local_a._2_2_ == 0) break;
      uVar1 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_a + 5),
                            *(undefined2 *)((int)(undefined4 *)local_a + 0x16),0x95);
      uVar2 = in_DX | uVar1;
      if (uVar2 != 0) {
        iVar4 = *(int *)(uVar1 + 0x12) * 4;
        FUN_1d01_05c1(*(undefined2 *)(iVar4 + 0x423a),*(undefined2 *)(iVar4 + 0x423c),0x28);
      }
      local_a = (undefined4 *)*local_a;
      in_DX = uVar2;
    }
    FUN_437f_06be(puVar3,uVar5);
  }
  return 0;
}

