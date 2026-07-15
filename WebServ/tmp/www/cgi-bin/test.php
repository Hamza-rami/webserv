#!/usr/bin/php-cgi
<?php

// --- Headers ---
header("Content-Type: text/html");
// header("Set-Cookie: cgi_test=works; Path=/");

// --- Body ---
echo "<html><body>";
echo "<h1>CGI Environment Dump</h1>";

// Print all environment variables
echo "<h2>Environment Variables</h2>";
echo "<ul>";

$env = getenv();
ksort($env);

foreach ($env as $key => $value) {
    echo "<li><b>$key</b> = $value</li>";
}

echo "</ul>";

// Request method
$method = $_SERVER['REQUEST_METHOD'] ?? 'N/A';
echo "<h2>Request Method: $method</h2>";

// Query string
echo "<p><b>QUERY_STRING:</b> " . ($_SERVER['QUERY_STRING'] ?? '') . "</p>";

// Cookies
echo "<p><b>HTTP_COOKIE:</b> " . ($_SERVER['HTTP_COOKIE'] ?? '') . "</p>";

// --- POST Body ---
if ($method === "POST") {
    $length = isset($_SERVER['CONTENT_LENGTH']) ? (int)$_SERVER['CONTENT_LENGTH'] : 0;
    $body = ($length > 0) ? fread(STDIN, $length) : "";

    echo "<h2>POST Body</h2>";
    echo "<pre>" . htmlspecialchars($body) . "</pre>";
}

echo "</body></html>";
?>