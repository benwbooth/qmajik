/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4ac8_13a5 at 4ac8:13a5
 * Census entries: 42D8:13A5
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4ac8_13a5(void)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  uint uVar3;
  uint uVar4;
  undefined2 uVar5;
  undefined4 *local_6;
  uint uStack_4;
  
  uVar5 = 0x4fe3;
  puVar1 = DAT_5057_013f;
  do {
    local_6 = (undefined4 *)puVar1;
    uStack_4 = (uint)((ulong)puVar1 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && uStack_4 == 0) {
      return 0;
    }
    if (*(char *)((int)local_6 + 0x27) == '\x05') {
      if (((DAT_5057_0145 != uStack_4) || (DAT_5057_0143 != local_6)) &&
         ((*(byte *)((int)local_6 + 0x2d) & 2) != 0)) {
        uVar4 = DAT_5057_0145;
        uVar3 = FUN_141d_0ea1(*(undefined1 *)((int)DAT_5057_0143 + 0x2b),
                              *(undefined1 *)(DAT_5057_0143 + 0xb),
                              *(undefined1 *)((int)local_6 + 0x2b),*(undefined1 *)(local_6 + 0xb),
                              uVar5);
        uVar4 = uVar4 | uVar3;
        if (uVar4 != 0) {
          uVar5 = FUN_1f48_005f(local_6,uStack_4);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x364,0x62bd,
                        uVar5,uVar4);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        puVar2 = DAT_5057_0143;
        *(undefined2 *)((int)local_6 + 0x12) = DAT_5057_0145;
        *(undefined4 **)(local_6 + 4) = puVar2;
        FUN_3f51_41f9(local_6,uStack_4,1);
      }
    }
    puVar1 = (undefined4 *)*puVar1;
  } while( true );
}

