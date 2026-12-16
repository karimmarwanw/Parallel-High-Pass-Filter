$ErrorActionPreference = 'Stop'

$compiler = Get-Command cl.exe -CommandType Application -ErrorAction SilentlyContinue
if (-not $compiler) {
    throw 'Run this script from Developer PowerShell for Visual Studio with the C++ toolset installed.'
}

$repo = Split-Path -Parent $PSScriptRoot
$sourceDir = Join-Path $repo 'src'
$source = Get-Content -LiteralPath (Join-Path $sourceDir 'hpf_omp.cpp') -Raw
$common = Join-Path $sourceDir 'common.cpp'
$harness = Join-Path $PSScriptRoot 'bench_omp_schedules.cpp'
$inputImage = Join-Path $repo 'data/test.png'

# Build both layouts from the actual filter, varying only the work-sharing clauses.
$rowSchedule = [regex]'(?m)^([ \t]*#[ \t]*pragma[ \t]+omp[ \t]+for[ \t]+)(?:collapse\(2\)[ \t]+)?schedule\([^\r\n)]*\)([ \t]*)(?=\r?$)'
if ($rowSchedule.Matches($source).Count -ne 1) {
    throw 'Expected one row-loop directive of the form #pragma omp for schedule(...) in src/hpf_omp.cpp.'
}
$schedules = [ordered]@{
    static = 'static'
    dynamic16 = 'dynamic, 16'
    guided = 'guided'
}
$layouts = [ordered]@{
    rows = ''
    collapsed = 'collapse(2) '
}

$buildDir = Join-Path ([IO.Path]::GetTempPath()) ('hpc-omp-schedules-' + [guid]::NewGuid())
$previousDynamic = [Environment]::GetEnvironmentVariable('OMP_DYNAMIC', 'Process')
$previousPath = $env:Path
New-Item -ItemType Directory -Path $buildDir | Out-Null
Push-Location -LiteralPath $buildDir
try {
    $variantFiles = foreach ($layout in $layouts.GetEnumerator()) {
        foreach ($entry in $schedules.GetEnumerator()) {
            $name = $entry.Key
            if ($layout.Key -eq 'collapsed') { $name = "collapsed_$name" }
            $replacement = '${1}' + $layout.Value + 'schedule(' + $entry.Value + ')${2}'
            $variant = $rowSchedule.Replace($source, $replacement, 1)
            $variantPath = "./filter_$name.cpp"

            # The harness calls the real filter function in each temporary copy.
            @"
#define main benchmark_cli_$name
$variant
#undef main

int filter_$name(const Image &input, Image &output, const float *kernel, int k, int offset)
{
    return filter_image(input, output, kernel, k, offset);
}
"@ | Set-Content -LiteralPath $variantPath -Encoding utf8
            $variantPath
        }
    }

    # Use the same LLVM OpenMP runtime for all six variants so collapse(2) is supported.
    if ($env:VCToolsRedistDir) {
        $runtime = Get-ChildItem -Path "$env:VCToolsRedistDir/debug_nonredist/x64/*OpenMP.LLVM/libomp*.x86_64.dll" |
            Where-Object { $_.Name -match '^libomp[0-9]+\.x86_64\.dll$' } | Select-Object -First 1
        if ($runtime) { $env:Path = $runtime.DirectoryName + ';' + $env:Path }
    }
    & $compiler.Source /nologo /std:c++17 /EHsc /O2 /openmp:llvm /we4849 /Fe:bench_omp_schedules.exe `
        "/I$sourceDir" @variantFiles $harness $common
    if ($LASTEXITCODE -ne 0) {
        throw "Benchmark build failed with exit code $LASTEXITCODE."
    }

    $env:OMP_DYNAMIC = 'FALSE'
    & ./bench_omp_schedules.exe $inputImage
    if ($LASTEXITCODE -ne 0) {
        throw "Benchmark failed with exit code $LASTEXITCODE."
    }
} finally {
    $env:Path = $previousPath
    [Environment]::SetEnvironmentVariable('OMP_DYNAMIC', $previousDynamic, 'Process')
    Pop-Location
    Get-ChildItem -LiteralPath $buildDir -File | ForEach-Object { Remove-Item -LiteralPath $_.FullName }
    Remove-Item -LiteralPath $buildDir
}
