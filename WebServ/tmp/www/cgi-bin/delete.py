#!/usr/bin/python3
import cgi
import socket
import os
import time

form = cgi.FieldStorage()
filename = form.getvalue('filename')
folder = form.getvalue('folder')


print("Content-Type: text/plain\r\n\r\n", end="")

print(filename + "  " + folder)
if filename and folder:
    try:
        host = "127.0.0.2"
        port = 2020
        path = f"/{folder}/{filename}"
        
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.connect((host, port))
        request = f"DELETE {path} HTTP/1.0\r\nHost: {host}\r\nConnection: close\r\n\r\n"
        sock.sendall(request.encode())
        sock.close() 

        local_path = f"./tmp/www/{folder}/{filename}"
        
        if not os.path.exists(local_path):
            print("HTTP/1.0 404 \r\n\r\nFile Not Found. or 405 Method Not Allowed ");
        else:
            print("HTTP/1.0 202 Accepted\r\n\r\nRequest sent to server.")

    except Exception as e:
        print(f"HTTP/1.0 500 Internal Server Error\r\n\r\nCGI Error: {str(e)}")
else:
    print("HTTP/1.0 400 Bad Request\r\n\r\nMissing filename/folder.")