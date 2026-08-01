/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_1724 at 1f48:1724
 * Census entries: 1758:1724
 */


undefined2 __cdecl16far FUN_1f48_1724(undefined4 param_1)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  bool bVar6;
  uint local_6;
  uint local_4;
  
  bVar6 = false;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  while( true ) {
    if (bVar6) {
      return 0;
    }
    iVar3 = (uint)*(byte *)(iVar2 + 0x26) * 4;
    local_4 = *(uint *)(iVar3 + 0x353c);
    local_6 = *(uint *)(iVar3 + 0x353a);
    for (iVar3 = 0; iVar3 < (int)(*(byte *)(iVar2 + 0x28) - 1); iVar3 = iVar3 + 1) {
      if ((local_4 < 5) && (local_4 < 4)) {
        bVar6 = CARRY2(local_6,local_6);
        local_6 = local_6 * 2;
        local_4 = local_4 * 2 + (uint)bVar6;
      }
      else {
        local_4 = local_4 + 4;
      }
    }
    uVar5 = (undefined2)((ulong)*(undefined4 *)(iVar2 + 0x14) >> 0x10);
    iVar3 = (int)*(undefined4 *)(iVar2 + 0x14);
    uVar1 = *(uint *)(iVar3 + 0x16);
    if ((local_4 <= uVar1) && ((uVar1 != local_4 || (local_6 <= *(uint *)(iVar3 + 0x14))))) break;
    bVar6 = true;
  }
  if (0x1d < *(byte *)(iVar2 + 0x28)) {
    return 0;
  }
  *(char *)(iVar2 + 0x28) = *(char *)(iVar2 + 0x28) + '\x01';
  FUN_4625_1249(8,0x4fe3);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x41e7,(char *)s_crow_feather_50ae_4919 + 0xc);
}

