/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_10be at 3f51:10be
 * Census entries: 3761:10BE
 */


undefined2 FUN_3f51_10be(void)

{
  byte *pbVar1;
  undefined4 *puVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  char *pcVar6;
  int in_stack_00000008;
  int in_stack_0000000a;
  undefined2 uVar7;
  undefined4 *puStack_6;
  int iStack_4;
  
  uVar7 = 0x4fe3;
  pcVar6 = (char *)s_long_knife_50ae_43f6 + 6;
  puVar2 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_000a +
            *(int *)((int)DAT_5057_0108 + in_stack_00000008 * 400 + in_stack_0000000a * 8) * 4);
  do {
    puStack_6 = (undefined4 *)puVar2;
    iStack_4 = (int)((ulong)puVar2 >> 0x10);
    if (puStack_6 == (undefined4 *)0x0 && iStack_4 == 0) {
      return 1;
    }
    uVar4 = FUN_141d_2648(*(undefined2 *)(puStack_6 + 5),*(undefined2 *)((int)puStack_6 + 0x16),0x55
                          ,uVar7);
    pcVar6 = (char *)((uint)pcVar6 | uVar4);
    if (pcVar6 == (char *)0x0) {
      iVar5 = FUN_141d_2648(*(undefined2 *)(puStack_6 + 5),*(undefined2 *)((int)puStack_6 + 0x16),
                            0x8085,uVar7);
      if (pcVar6 != (char *)0x0 || iVar5 != 0) {
        uVar3 = *(undefined4 *)((uint)*(byte *)((int)puStack_6 + 0x13) * 4 + 0x4187);
        *(undefined1 *)((int)DAT_5057_013b + in_stack_00000008 * 100 + in_stack_0000000a * 2) =
             *(undefined1 *)((int)uVar3 + (uint)*(byte *)((int)puStack_6 + 0x12) * 0xb);
        iVar5 = FUN_141d_1a33(in_stack_00000008,in_stack_0000000a);
        if (iVar5 == 0) {
          pbVar1 = (byte *)((int)DAT_5057_013b + in_stack_00000008 * 100 + in_stack_0000000a * 2 + 1
                           );
          *pbVar1 = *pbVar1 | 1;
        }
        else {
          FUN_1000_11c6(((in_stack_00000008 - DAT_5057_0114) + 1) * DAT_6194_098b,
                        ((in_stack_0000000a - DAT_5057_0116) + 1) * DAT_6194_09a3);
          DAT_5057_0060 =
               *(undefined1 *)((int)DAT_5057_013b + in_stack_00000008 * 100 + in_stack_0000000a * 2)
          ;
          FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
        }
        return 0;
      }
      pcVar6 = (char *)0x0;
    }
    puVar2 = (undefined4 *)*puVar2;
  } while( true );
}

