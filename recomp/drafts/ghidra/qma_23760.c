/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1c30 at 31b3:1c30
 * Census entries: 29C3:1C30
 */


int __cdecl16far FUN_31b3_1c30(int param_1,int param_2)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *local_6;
  int iStack_4;
  
  puVar1 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_0012 + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4
            );
  iVar2 = 0;
  do {
    local_6 = (undefined4 *)puVar1;
    iStack_4 = (int)((ulong)puVar1 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) {
LAB_31b3_1ca3:
      if (DAT_5057_0120 < 7) {
        iVar2 = iVar2 + 100;
      }
      else if (DAT_5057_0120 < 0xc) {
        iVar2 = iVar2 + 0x4b;
      }
      else if (DAT_5057_0120 < 0x11) {
        iVar2 = iVar2 + 0x32;
      }
      else {
        iVar2 = iVar2 + 0x19;
      }
      return iVar2;
    }
    if (*(int *)(local_6 + 2) == 0x25) {
      iVar2 = *(int *)((int)local_6 + 0x12);
      goto LAB_31b3_1ca3;
    }
    puVar1 = (undefined4 *)*puVar1;
  } while( true );
}

