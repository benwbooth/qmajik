/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4ac8_1191 at 4ac8:1191
 * Census entries: 42D8:1191
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4ac8_1191(void)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  uint uVar3;
  int iVar4;
  char *in_DX;
  char *pcVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined4 *local_a;
  char *pcStack_8;
  
  uVar7 = 0x4fe3;
  puVar1 = DAT_5057_013f;
  if (9 < DAT_5057_0120) {
    while( true ) {
      local_a = (undefined4 *)puVar1;
      pcStack_8 = (char *)((ulong)puVar1 >> 0x10);
      if (local_a == (undefined4 *)0x0 && pcStack_8 == (char *)0x0) break;
      uVar3 = FUN_141d_2648(*(undefined2 *)(local_a + 2),*(undefined2 *)((int)local_a + 10),0x1c,
                            uVar7);
      pcVar5 = (char *)((uint)in_DX | uVar3);
      if (((pcVar5 == (char *)0x0) || (*(int *)(uVar3 + 0x12) != 0x1b)) &&
         ((*(char *)((int)local_a + 0x27) == '\0' ||
          (((*(char *)((int)local_a + 0x27) == '\x02' || (*(char *)((int)local_a + 0x27) == '\r'))
           || (*(char *)((int)local_a + 0x27) == '\x0e')))))) {
        if ((DAT_5057_0145 != pcStack_8) || (pcVar5 = DAT_5057_0145, DAT_5057_0143 != local_a)) {
          iVar4 = FUN_174e_0573(100);
          pcVar5 = (char *)s_broad_sword_50ae_43a2 + 5;
          if (iVar4 <= DAT_5057_0120) {
            uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
            uVar3 = FUN_141d_0ea1(*(undefined1 *)((int)(undefined4 *)_DAT_5057_0143 + 0x2b),
                                  *(undefined1 *)((undefined4 *)_DAT_5057_0143 + 0xb),
                                  *(undefined1 *)((int)local_a + 0x2b),
                                  *(undefined1 *)(local_a + 0xb));
            uVar3 = (uint)pcVar5 | uVar3;
            if (uVar3 != 0) {
              uVar7 = FUN_1f48_005f(local_a,pcStack_8);
              FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x33a,0x62bd,
                            uVar7,uVar3);
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
            }
            *(undefined1 *)((int)local_a + 0x2e) = 0x61;
            FUN_141d_2521(local_a,pcStack_8,0x1c,0,0x1b,0,0);
            FUN_141d_2521(local_a,pcStack_8,0x9c,0,1,0,0);
            *(char *)((int)local_a[5] + 0x19) = *(byte *)((int)local_a[5] + 0x19) / 3 + 1;
            *(char *)((int)local_a[5] + 0xd) = *(char *)((int)local_a[5] + 0xd) << 1;
            *(char *)((int)local_a[5] + 6) = *(char *)((int)local_a[5] + 6) << 1;
            *(char *)((int)local_a[5] + 0xc) = *(char *)((int)local_a[5] + 0xc) << 1;
            pcVar5 = DAT_5057_0145;
            puVar2 = DAT_5057_0143;
            *(undefined2 *)((int)local_a + 0x12) = DAT_5057_0145;
            *(undefined4 **)(local_a + 4) = puVar2;
            FUN_3f51_41f9(local_a,pcStack_8,1);
          }
        }
      }
      in_DX = pcVar5;
      puVar1 = (undefined4 *)*puVar1;
    }
  }
  return 0;
}

