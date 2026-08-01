/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_06a3 at 1f48:06a3
 * Census entries: 1758:06A3
 */


undefined2 __cdecl16far FUN_1f48_06a3(int *param_1,int *param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int local_6;
  int local_4;
  
  iVar1 = FUN_1af5_1b6a(*param_1,*param_2,0x4fe3);
  if (iVar1 != 0) {
    return 1;
  }
  iVar2 = 2;
  iVar1 = FUN_174e_0573(3);
  iVar3 = (2 - iVar1) + *param_1;
  iVar1 = FUN_174e_0573(3);
  local_6 = (2 - iVar1) + *param_2;
  do {
    local_4 = 0;
    while( true ) {
      iVar1 = FUN_1af5_1b6a(iVar3,local_6);
      if ((iVar1 != 0) || (0x40 < iVar2)) {
        if (iVar2 < 0x41) {
          *param_1 = iVar3;
          *param_2 = local_6;
          return 1;
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x41e2,(char *)s_crow_feather_50ae_4919 + 0xc);
      }
      if (0x1f < local_4) break;
      iVar1 = FUN_174e_0573(iVar2 * 2 + -1);
      iVar3 = (iVar2 - iVar1) + *param_1;
      iVar1 = FUN_174e_0573(iVar2 * 2 + -1);
      local_6 = (iVar2 - iVar1) + *param_2;
      local_4 = local_4 + 1;
    }
    iVar2 = iVar2 + 2;
  } while( true );
}

