#!/usr/bin/python3

import os
import sys
import time

# --- Headers ---
print("Content-Type: text/html")
print("Set-Cookie: cgi_test=works; Path=/")
print("")

# --- Body ---
print("<html><body>")
print("<h1>CGI Environment Dump</h1>")

# Print all environment variables
print("<h2>Environment Variables</h2>")
print("<ul>")
for key, value in sorted(os.environ.items()):
    print(f"<li><b>{key}</b> = {value}</li>")
print("</ul>")

# Show request method clearly
method = os.environ.get("REQUEST_METHOD", "N/A")
print(f"<h2>Request Method: {method}</h2>")

# Show query string
print(f"<p><b>QUERY_STRING:</b> {os.environ.get('QUERY_STRING', '')}</p>")


# Show cookies (FIXED typo here)
print(f"<p><b>HTTP_COOKIE:</b> {os.environ.get('HTTP_COOKIE', '')}</p>")

# --- POST Body ---
if method == "POST":
    try:
        content_length = int(os.environ.get("CONTENT_LENGTH", 0))
        body = sys.stdin.read(content_length) if content_length > 0 else ""
        print("<h2>POST Body</h2>")
        print(f"<pre>{body}</pre>")
    except Exception as e:
        print(f"<p>Error reading POST body: {e}</p>")

print("</body></html>")
