/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: qma_3ac8b at 4ac8:000b
 * Census entries: 42D8:000B
 */


undefined2 qma_3ac8b(void)

{
  undefined4 *puVar1;
  undefined4 *puStack_6;
  int iStack_4;
  
  puVar1 = DAT_5057_0131;
  while( true ) {
    puStack_6 = (undefined4 *)puVar1;
    iStack_4 = (int)((ulong)puVar1 >> 0x10);
    if (puStack_6 == (undefined4 *)0x0 && iStack_4 == 0) {
      FUN_141d_26de(DAT_5057_0120 * -3 + 700,0,0,0,0,0,0,DAT_5057_0120 * -3 + 700,0x9b,0);
      if (0x32 < DAT_5057_0120) {
        FUN_141d_26de(DAT_5057_0120 * -3 + 0x140,0,0,0,0,0,0,DAT_5057_0120 * -3 + 0x140,0xad,0);
      }
      return 0;
    }
    if (*(int *)(puStack_6 + 3) == 0x9b) break;
    puVar1 = (undefined4 *)*puVar1;
  }
  return 0;
}

