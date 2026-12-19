$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$toolRoot = Join-Path $repoRoot '.tools\limine'
$archive = Join-Path $toolRoot 'limine-binary-12.12.0.tar.gz'
$archiveUrl = 'https://github.com/limine-bootloader/limine/releases/download/v12.12.0/limine-binary-12.12.0.tar.gz'
$expectedHash = 'C79F417DBDA8F431C6907F1306DA83205FE4200130D7D5011786D290E860FF40'
$buildRoot = Join-Path $repoRoot 'build'
$espRoot = Join-Path $buildRoot 'esp'
$clang = Join-Path $env:ProgramFiles 'LLVM\bin\clang.exe'
$lld = Join-Path $env:ProgramFiles 'LLVM\bin\ld.lld.exe'

if (-not (Test-Path $clang)) {
    throw "Clang not found at '$clang'. Install LLVM as described in docs/DEVELOPMENT_WINDOWS.md."
}
if (-not (Test-Path $lld)) {
    throw "LLD not found at '$lld'. Install LLVM as described in docs/DEVELOPMENT_WINDOWS.md."
}

New-Item -ItemType Directory -Force -Path $toolRoot, $buildRoot | Out-Null
if (-not (Test-Path $archive)) {
    Write-Host 'Downloading the pinned Limine v12.12.0 binary archive...'
    Invoke-WebRequest -Uri $archiveUrl -OutFile $archive
}

$actualHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $archive).Hash
if ($actualHash -ne $expectedHash) {
    throw "Limine archive SHA-256 mismatch. Expected $expectedHash; got $actualHash. The archive will not be used."
}
Write-Host "Limine archive SHA-256 verified: $actualHash"

$limineDirectory = Join-Path $toolRoot 'limine-binary'
$efiLoader = Join-Path $limineDirectory 'BOOTX64.EFI'
if (-not (Test-Path $efiLoader)) {
    & tar.exe -xzf $archive -C $toolRoot
    if ($LASTEXITCODE -ne 0) {
        throw "Extracting Limine failed with exit code $LASTEXITCODE."
    }
}
if (-not (Test-Path $efiLoader)) {
    throw "The verified archive did not contain the expected file '$efiLoader'."
}

$objectFile = Join-Path $buildRoot 'kernel.o'
$keyboardObjectFile = Join-Path $buildRoot 'keyboard.o'
$shellObjectFile = Join-Path $buildRoot 'shell.o'
$kernelFile = Join-Path $buildRoot 'kernel.elf'
$compileArgs = @(
    '--target=x86_64-unknown-none-elf',
    '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
    '-ffreestanding', '-fno-stack-protector', '-fno-pic',
    '-mno-red-zone', '-mno-mmx', '-mno-sse', '-mno-sse2', '-mcmodel=kernel', '-c',
    (Join-Path $repoRoot 'kernel\kernel.c'), '-o', $objectFile
)
& $clang @compileArgs
if ($LASTEXITCODE -ne 0) {
    throw "Clang failed with exit code $LASTEXITCODE."
}

$keyboardCompileArgs = @(
    '--target=x86_64-unknown-none-elf',
    '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
    '-ffreestanding', '-fno-stack-protector', '-fno-pic',
    '-mno-red-zone', '-mno-mmx', '-mno-sse', '-mno-sse2', '-mcmodel=kernel', '-c',
    (Join-Path $repoRoot 'kernel\keyboard.c'), '-o', $keyboardObjectFile
)
& $clang @keyboardCompileArgs
if ($LASTEXITCODE -ne 0) {
    throw "Clang failed to compile the keyboard driver with exit code $LASTEXITCODE."
}

$shellCompileArgs = @(
    '--target=x86_64-unknown-none-elf',
    '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
    '-ffreestanding', '-fno-stack-protector', '-fno-pic',
    '-mno-red-zone', '-mno-mmx', '-mno-sse', '-mno-sse2', '-mcmodel=kernel', '-c',
    (Join-Path $repoRoot 'kernel\shell.c'), '-o', $shellObjectFile
)
& $clang @shellCompileArgs
if ($LASTEXITCODE -ne 0) {
    throw "Clang failed to compile the shell with exit code $LASTEXITCODE."
}

$consoleObjects = @()
foreach ($module in @('tty', 'console_display', 'memory', 'pmm', 'interrupts', 'ramfs', 'fs_commands', 'timer', 'gdt', 'heap', 'ata', 'diskfs', 'memory_ops', 'editor', 'user', 'installer')) {
    $moduleObject = Join-Path $buildRoot "$module.o"
    $moduleArgs = @(
        '--target=x86_64-unknown-none-elf',
        '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
        '-ffreestanding', '-fno-stack-protector', '-fno-pic',
        '-mno-red-zone', '-mno-mmx', '-mno-sse', '-mno-sse2', '-mcmodel=kernel', '-c',
        (Join-Path $repoRoot "kernel\$module.c"), '-o', $moduleObject
    )
    & $clang @moduleArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Clang failed to compile $module with exit code $LASTEXITCODE."
    }
    $consoleObjects += $moduleObject
}

$exceptionObject = Join-Path $buildRoot 'exceptions.o'
& $clang '--target=x86_64-unknown-none-elf' '-c' (Join-Path $repoRoot 'kernel\exceptions.S') '-o' $exceptionObject
if ($LASTEXITCODE -ne 0) { throw "Exception stubs failed to assemble with exit code $LASTEXITCODE." }
$gdtObject = Join-Path $buildRoot 'gdt_load.o'
& $clang '--target=x86_64-unknown-none-elf' '-c' (Join-Path $repoRoot 'kernel\gdt_load.S') '-o' $gdtObject
if ($LASTEXITCODE -ne 0) { throw "GDT loader failed to assemble with exit code $LASTEXITCODE." }

$helloObject = Join-Path $buildRoot 'hello.o'
$helloElf = Join-Path $buildRoot 'hello.elf'
& $clang '--target=x86_64-unknown-none-elf' '-std=c11' '-O2' '-ffreestanding' '-fno-stack-protector' '-fno-pic' '-mno-red-zone' '-mno-sse' '-mno-sse2' '-mno-mmx' '-c' (Join-Path $repoRoot 'user\hello.c') '-o' $helloObject
if ($LASTEXITCODE -ne 0) { throw 'User program compilation failed.' }
& $lld '-static' '-nostdlib' '-T' (Join-Path $repoRoot 'user\linker.ld') '-o' $helloElf $helloObject
if ($LASTEXITCODE -ne 0) { throw 'User program linking failed.' }
$userObjects = @()
foreach ($assembly in @('user_entry', 'hello_blob', 'installer_blob')) {
    $assemblyObject = Join-Path $buildRoot "$assembly.o"
    & $clang '--target=x86_64-unknown-none-elf' '-c' '-I' $repoRoot (Join-Path $repoRoot "kernel\$assembly.S") '-o' $assemblyObject
    if ($LASTEXITCODE -ne 0) { throw "Failed to assemble $assembly." }
    $userObjects += $assemblyObject
}

$linkArgs = @('-nostdlib', '-static', '-T', (Join-Path $repoRoot 'kernel\linker.ld'), '-o', $kernelFile, $objectFile, $keyboardObjectFile, $shellObjectFile, $exceptionObject, $gdtObject) + $consoleObjects + $userObjects
& $lld @linkArgs
if ($LASTEXITCODE -ne 0) {
    throw "LLD failed with exit code $LASTEXITCODE."
}

# Only replace the generated ESP directory inside this repository's build folder.
if (Test-Path $espRoot) {
    $resolvedEsp = (Resolve-Path -LiteralPath $espRoot).Path
    $expectedEsp = [System.IO.Path]::GetFullPath((Join-Path $buildRoot 'esp'))
    if ($resolvedEsp -ne $expectedEsp) {
        throw "Unexpected ESP path: $resolvedEsp"
    }
    Remove-Item -LiteralPath $espRoot -Recurse -Force
}
$bootDirectory = Join-Path $espRoot 'boot'
$efiDirectory = Join-Path $espRoot 'EFI\BOOT'
New-Item -ItemType Directory -Force -Path $bootDirectory, $efiDirectory | Out-Null
Copy-Item -LiteralPath $efiLoader -Destination (Join-Path $efiDirectory 'BOOTX64.EFI')
Copy-Item -LiteralPath (Join-Path $repoRoot 'limine.conf') -Destination (Join-Path $espRoot 'limine.conf')
Copy-Item -LiteralPath $kernelFile -Destination (Join-Path $bootDirectory 'kernel.elf')

Write-Host "Built kernel: $kernelFile"
Write-Host "Prepared UEFI boot files: $espRoot"
