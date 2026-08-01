/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_28ec at 3bd6:28ec
 * Census entries: 33E6:28EC
 */


undefined2 __cdecl16far FUN_3bd6_28ec(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  
  iVar1 = -1;
  do {
    if (1 < iVar1) {
      return 1;
    }
    for (iVar2 = -1; iVar2 < 2; iVar2 = iVar2 + 1) {
      if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar1) * 400 + (param_2 + iVar2) * 8 + 6) != 3) {
        return 0;
      }
    }
    iVar1 = iVar1 + 1;
  } while( true );
}

