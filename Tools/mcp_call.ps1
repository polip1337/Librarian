# Calls the Unreal MCP server (HTTP, JSON-RPC) from PowerShell 5.1 or 7. One call at a time.
# Start the editor first:  UnrealEditor.exe Librarian.uproject -ModelContextProtocolStartServer
# Usage (ArgumentsJson is a JSON object string):
#   Tools\mcp_call.ps1 -Tool list_toolsets
#   Tools\mcp_call.ps1 -Tool describe_toolset -ArgumentsJson '{"toolset_name":"EditorToolset.EditorAppToolset"}'
#   Tools\mcp_call.ps1 -Tool call_tool -ArgumentsJson '{"toolset_name":"...","tool_name":"...","arguments":{}}'
param(
    [Parameter(Mandatory)][string]$Tool,
    [string]$ArgumentsJson = '{}',
    [int]$Port = 8000,
    [string]$Path = '/mcp',
    [string]$OutFile
)
$ErrorActionPreference = 'Stop'
$u = "http://127.0.0.1:$Port$Path"
$h = @{ 'Accept' = 'application/json, text/event-stream' }
$toolArgs = $ArgumentsJson | ConvertFrom-Json

function Send($obj) {
    Invoke-WebRequest -Uri $u -Method Post -ContentType 'application/json' -Headers $h -UseBasicParsing `
        -Body ($obj | ConvertTo-Json -Depth 20 -Compress)
}

$init = Send @{ jsonrpc = '2.0'; id = 1; method = 'initialize'; params = @{
    protocolVersion = '2025-06-18'; capabilities = @{}; clientInfo = @{ name = 'shelfwright-mcp-call'; version = '1' } } }
$sid = $init.Headers['Mcp-Session-Id']
if ($sid) { $h['Mcp-Session-Id'] = $sid }
$null = Send @{ jsonrpc = '2.0'; method = 'notifications/initialized' }

$r = Send @{ jsonrpc = '2.0'; id = 2; method = 'tools/call'; params = @{ name = $Tool; arguments = $toolArgs } }
$o = $r.Content | ConvertFrom-Json
if ($o.error) { throw ("MCP error: " + ($o.error | ConvertTo-Json -Depth 5)) }
$text = ($o.result.content | ForEach-Object { $_.text }) -join "`n"
if ($OutFile) { $text | Out-File -FilePath $OutFile -Encoding utf8 }
$text
