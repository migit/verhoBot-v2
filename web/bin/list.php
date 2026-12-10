<?php
header('Content-Type: application/json');
header('Cache-Control: no-store');
$out = [];
foreach (glob(__DIR__ . '/*.bin') as $f) {
    $out[] = ['name' => basename($f), 'size' => filesize($f), 'mtime' => filemtime($f)];
}
usort($out, function ($a, $b) { return $b['mtime'] <=> $a['mtime']; });
echo json_encode($out);
