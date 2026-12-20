$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$clang = Join-Path $env:ProgramFiles 'LLVM\bin\clang.exe'
$source = Join-Path $root 'build\ramfs-check.c'
$binary = Join-Path $root 'build\ramfs-check.exe'
$code = @'
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ramfs.h"
int main(void) {
  static uint8_t elf[4664], image[RAMFS_IMAGE_SIZE]; uint32_t node,size;
  memset(elf,0,sizeof elf); elf[0]=0x7f;elf[1]='E';elf[2]='L';elf[3]='F';
  for(uint32_t i=4;i<sizeof elf;i++) elf[i]=(uint8_t)(i*17u);
  ramfs_init();
  if(ramfs_write_bytes(0,"/home/demo",elf,sizeof elf)!=FS_OK)return 1;
  if(ramfs_lookup(0,"/home/demo",&node)!=FS_OK)return 2;
  const uint8_t *p=ramfs_bytes(node,&size);if(!p||size!=sizeof elf||memcmp(p,elf,size))return 3;
  if(ramfs_append_bytes(0,"/home/demo",elf,16)!=FS_OK)return 13;
  if(ramfs_lookup(0,"/home/demo",&node)!=FS_OK)return 14;
  p=ramfs_bytes(node,&size);if(!p||size!=sizeof elf+16||memcmp(p+sizeof elf,elf,16))return 15;
  if(ramfs_copy(0,"/home/demo","/home/copy")!=FS_OK)return 4;
  if(ramfs_lookup(0,"/home/copy",&node)!=FS_OK)return 5;
  p=ramfs_bytes(node,&size);if(!p||size!=sizeof elf+16||memcmp(p,elf,sizeof elf)||memcmp(p+sizeof elf,elf,16))return 6;
  ramfs_export(image);ramfs_init();if(!ramfs_import(image))return 7;
  if(ramfs_lookup(0,"/home/demo",&node)!=FS_OK)return 8;
  p=ramfs_bytes(node,&size);if(!p||size!=sizeof elf+16||memcmp(p,elf,sizeof elf)||memcmp(p+sizeof elf,elf,16))return 9;
  if(ramfs_remove(0,"/home/copy")!=FS_OK)return 10;
  if(ramfs_write(0,"/home/demo","text",0)!=FS_OK)return 11;
  if(ramfs_lookup(0,"/home/demo",&node)!=FS_OK||ramfs_node(node)->size!=4)return 12;
  puts("RAM FS ELF-sized write, copy, snapshot and release passed");return 0;
}
'@
Set-Content -LiteralPath $source -Value $code
& $clang '-std=c11' '-Wall' '-Wextra' '-Werror' '-I' (Join-Path $root 'kernel') $source (Join-Path $root 'kernel\ramfs.c') '-o' $binary
if ($LASTEXITCODE -ne 0) { throw 'RAM FS test harness compilation failed.' }
& $binary
if ($LASTEXITCODE -ne 0) { throw "RAM FS test failed with exit code $LASTEXITCODE." }
