/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_1e87 at 1d01:1e87
 * Census entries: 1511:1E87
 */


undefined2 __cdecl16far FUN_1d01_1e87(undefined2 param_1,undefined2 param_2,undefined4 *param_3)

{
  undefined4 *puVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined4 local_6;
  
  iVar3 = 0;
  uVar4 = (undefined2)((ulong)param_3 >> 0x10);
  puVar1 = (undefined4 *)param_3;
  iVar2 = (uint)*(byte *)((int)puVar1 + 0x13) * 4;
  if ((((char *)*(int *)(iVar2 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8) ||
      (*(int *)(iVar2 + 0x4187) + (uint)*(byte *)((int)puVar1 + 0x12) * 0xb != 0x3e2d)) ||
     (*(char *)((int)puVar1 + 0xf) != '\a')) {
    return 0;
  }
  if ((*(uint *)(puVar1 + 4) & 1) != 0) {
    local_6 = (undefined4 *)*param_3;
    goto LAB_1d01_1f8c;
  }
  do {
    local_6 = (undefined4 *)0x0;
LAB_1d01_1f8c:
    while( true ) {
      if ((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) {
        return 0;
      }
      iVar2 = (uint)*(byte *)((int)(undefined4 *)local_6 + 0x13) * 4;
      if ((char *)*(int *)(iVar2 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8) {
        return 0;
      }
      if (*(int *)(iVar2 + 0x4187) + (uint)*(byte *)((int)(undefined4 *)local_6 + 0x12) * 0xb !=
          0x4150) {
        return 0;
      }
      if (*(char *)((int)(undefined4 *)local_6 + 0xf) != '\a') {
        return 0;
      }
      iVar3 = iVar3 + 1;
      if (iVar3 == 0xd) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b((char *)s_pair_of_slippers_50ae_4543 + 6,(char *)s_long_knife_50ae_43f6 + 8,
                      0x4fe3);
      }
      if ((*(uint *)((undefined4 *)local_6 + 4) & 1) == 0) break;
      local_6 = (undefined4 *)*local_6;
    }
  } while( true );
}

