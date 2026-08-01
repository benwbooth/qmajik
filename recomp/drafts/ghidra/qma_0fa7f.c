/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_05ff at 1f48:05ff
 * Census entries: 1758:05FF
 */


int __cdecl16far FUN_1f48_05ff(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined2 local_6;
  
  uVar1 = *(undefined4 *)(param_1 * 0xc + 0x3144);
  local_6 = (int)uVar1;
  for (iVar2 = 0;
      ((int)(uint)*(byte *)(local_6 + 0x15) <= param_2 && (iVar2 < *(int *)(param_1 * 0xc + 0x3148))
      ); iVar2 = iVar2 + 1) {
    local_6 = local_6 + 0x32;
  }
  return iVar2;
}

