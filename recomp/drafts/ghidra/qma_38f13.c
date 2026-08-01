/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_07d3 at 4874:07d3
 * Census entries: 4084:07D3
 */


char * __cdecl16far FUN_4874_07d3(byte *param_1)

{
  char *pcVar1;
  uint uVar2;
  char *pcVar3;
  undefined2 uVar4;
  int local_4;
  
  pcVar3 = (char *)0x0;
  local_4 = 10;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  if ((*param_1 == 0x30) && (((byte *)param_1)[1] == 0x78)) {
    local_4 = 0x10;
    param_1 = (byte *)CONCAT22(uVar4,(byte *)param_1 + 2);
  }
  do {
    if (*param_1 == 0) {
      return pcVar3;
    }
    uVar2 = (uint)*param_1;
    if ((uVar2 < 0x30) || (0x39 < uVar2)) {
      uVar2 = uVar2 & 0xdf;
      if ((uVar2 < 0x41) || (0x46 < uVar2)) {
        return (char *)0x0;
      }
      pcVar1 = (char *)s_you_were_not_blind__5f81_05db + 0xe + uVar2;
    }
    else {
      pcVar1 = (char *)s_it_was_not_blind__5f81_05ef + 1 + uVar2;
    }
    pcVar3 = pcVar1 + (int)pcVar3 * local_4;
    param_1 = (byte *)CONCAT22(param_1._2_2_,(byte *)param_1 + 1);
  } while( true );
}

