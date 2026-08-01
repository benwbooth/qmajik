/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_0884 at 3844:0884
 * Census entries: 3054:0884
 */


undefined2 __cdecl16far FUN_3844_0884(undefined4 param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined2 uVar3;
  undefined4 *local_a;
  int iStack_8;
  undefined4 *local_6;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  for (puVar1 = (undefined4 *)*(undefined4 *)(iVar2 + 0x18); local_a = (undefined4 *)puVar1,
      iStack_8 = (int)((ulong)puVar1 >> 0x10), local_a != (undefined4 *)0x0 || iStack_8 != 0;
      puVar1 = (undefined4 *)*puVar1) {
    *(uint *)(local_a + 4) = *(uint *)(local_a + 4) & 0xfffb;
  }
  if (*(int *)(iVar2 + 0x1c) != 0 || *(int *)(iVar2 + 0x1e) != 0) {
    local_6 = (undefined4 *)*(undefined4 *)(iVar2 + 0x1c);
    for (iVar2 = 0; iVar2 < 0x10; iVar2 = iVar2 + 1) {
      for (puVar1 = (undefined4 *)*local_6; local_a = (undefined4 *)puVar1,
          iStack_8 = (int)((ulong)puVar1 >> 0x10), local_a != (undefined4 *)0x0 || iStack_8 != 0;
          puVar1 = (undefined4 *)*puVar1) {
        *(uint *)(local_a + 4) = *(uint *)(local_a + 4) & 0xfffb;
      }
      local_6 = (undefined4 *)CONCAT22(local_6._2_2_,(undefined4 *)local_6 + 1);
    }
  }
  return 0;
}

