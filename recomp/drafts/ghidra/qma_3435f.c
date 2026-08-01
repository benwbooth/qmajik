/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0b6f at 437f:0b6f
 * Census entries: 3B8F:0B6F
 */


undefined2 __cdecl16far FUN_437f_0b6f(void)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  int iVar3;
  undefined2 uVar4;
  undefined4 *local_e;
  int iStack_c;
  undefined2 local_6;
  undefined2 local_4;
  
  uVar4 = 0x4fe3;
  iVar3 = 0;
  local_4 = 0;
  local_6 = 0;
  while (uVar1 = *(undefined4 *)(iVar3 * 4 + 0x1a8), iVar3 = iVar3 + 1, puVar2 = DAT_5057_0131,
        (int)uVar1 != 0 || (int)((ulong)uVar1 >> 0x10) != 0) {
    FUN_44f9_0764(0x131,(char *)s_broad_sword_50ae_43a2 + 5,&local_6);
  }
  while( true ) {
    local_e = (undefined4 *)puVar2;
    iStack_c = (int)((ulong)puVar2 >> 0x10);
    if (local_e == (undefined4 *)0x0 && iStack_c == 0) break;
    puVar2 = (undefined4 *)*puVar2;
    FUN_141d_286c(0x131,(char *)s_broad_sword_50ae_43a2 + 5,local_e,iStack_c,uVar4);
  }
  DAT_5057_0131 = (undefined4 *)CONCAT22(local_4,local_6);
  FUN_437f_07eb();
  FUN_437f_0917();
  FUN_437f_0a43();
  return 0;
}

