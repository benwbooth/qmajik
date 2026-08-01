/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_097d at 141d:097d
 * Census entries: 0C2D:097D
 */


int __cdecl16far FUN_141d_097d(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int local_6;
  int local_4;
  
  if (param_1 == 0) {
    local_6 = 0;
  }
  else {
    local_6 = param_1;
    if (param_1 < 0) {
      local_6 = -param_1;
    }
    local_6 = param_1 / local_6;
  }
  if (param_2 == 0) {
    local_4 = 0;
  }
  else {
    local_4 = param_2;
    if (param_2 < 0) {
      local_4 = -param_2;
    }
    local_4 = param_2 / local_4;
  }
  iVar1 = 1;
  do {
    if (9 < iVar1) {
      return 0;
    }
    for (iVar2 = 1; iVar2 < 10; iVar2 = iVar2 + 1) {
      if ((((*(int *)(iVar1 * 2 + 0x24) == local_6) && (*(int *)(iVar2 * 2 + 0x10) == local_4)) &&
          (iVar1 == iVar2)) && (iVar1 != 5)) {
        return iVar1;
      }
    }
    iVar1 = iVar1 + 1;
  } while( true );
}

