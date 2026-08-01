/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4ac8_14ae at 4ac8:14ae
 * Census entries: 42D8:14AE
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4ac8_14ae(void)

{
  undefined4 *puVar1;
  uint uVar2;
  uint uVar3;
  undefined2 uVar4;
  undefined4 *local_6;
  uint uStack_4;
  
  uVar4 = 0x4fe3;
  puVar1 = DAT_5057_013f;
  do {
    local_6 = (undefined4 *)puVar1;
    uStack_4 = (uint)((ulong)puVar1 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && uStack_4 == 0) {
      return 0;
    }
    if (*(char *)((int)local_6 + 0x27) == '\x05') {
      if ((DAT_5057_0145 != uStack_4) || (DAT_5057_0143 != local_6)) {
        uVar3 = DAT_5057_0145;
        uVar2 = FUN_141d_0ea1(*(undefined1 *)((int)DAT_5057_0143 + 0x2b),
                              *(undefined1 *)(DAT_5057_0143 + 0xb),
                              *(undefined1 *)((int)local_6 + 0x2b),*(undefined1 *)(local_6 + 0xb),
                              uVar4);
        uVar3 = uVar3 | uVar2;
        if (uVar3 != 0) {
          uVar4 = FUN_1f48_005f(local_6,uStack_4);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x37b,0x62bd,
                        uVar4,uVar3);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        *(undefined2 *)((int)local_6 + 0x12) = 0;
        *(undefined2 *)(local_6 + 4) = 0;
        FUN_3f51_41f9(local_6,uStack_4,2);
      }
    }
    puVar1 = (undefined4 *)*puVar1;
  } while( true );
}

