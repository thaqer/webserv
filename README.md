*This project has been created as part of the 42 curriculum by dqaddomi, malsharq, tbaniatt.*

# webserv

## Description

webserv is an HTTP/1.1 web server written from scratch in C++98. The goal of the project is to understand how a real web server works — how it listens for connections, reads HTTP requests, and sends back responses — without using any external libraries.

The server is fully non-blocking: it uses a single `poll()` call to handle all clients, listening sockets, and CGI pipes at the same time. It supports multiple virtual servers running on different ports from one config file.

The server can serve static websites, handle file uploads, delete files, run CGI scripts (Python, PHP, Perl), and list directory contents. It reads its settings from a config file.

## Features

- Non-blocking I/O driven by a single `poll()` loop
- Multiple virtual servers (multiple `server {}` blocks in one config file)
- HTTP methods: `GET`, `HEAD`, `POST`, `DELETE` (others get `501`)
- Static file serving with correct MIME types
- Directory listing (autoindex)
- File uploads (raw POST body; filename extracted from multipart/form-data headers)
- CGI execution via `fork` + pipes (Python, PHP, Perl, or any interpreter)
- Non-blocking CGI: CGI stdin/stdout are tracked across `poll()` iterations
- Chunked transfer encoding (request parsing and de-chunking before CGI)
- HTTP redirects
- Custom error pages per status code
- Client timeout handling (30 seconds), and `504 Gateway Timeout` for a CGI script that runs too long
- Keep-alive connections

## Instructions

### Requirements

- A C++ compiler that supports C++98 
- Make
- Python 3 and/or PHP-CGI if you want to test CGI scripts

### Compile

From the root of the repository:

```bash
make
```

This produces the `webserv` binary. Other Makefile targets:

```bash
make clean    # remove object files
make fclean   # remove object files and the binary
make re       # fclean + all
```

### Run

```bash
./webserv [configuration_file]
```

If no config file is given, it defaults to `config/web.conf`. Run it from the repository root, because the paths in the config are relative to it.

The included `config/web.conf` starts two servers:

| Address | What is there |
|---|---|
| `http://127.0.0.1:8080/` | `www/site_a`: the main test site |
| `/list/` | a directory listing (autoindex) |
| `/with-index/` | a folder with autoindex off and no index file (`403`) |
| `/redirect-me` | a `301` redirect to `/with-index/` |
| `/upload/` | upload with `POST`, read back with `GET` |
| `/delete/` | the same folder, where `DELETE` is allowed |
| `/tiny-body/` | accepts at most 16 bytes, so larger bodies get `413` |
| `/cgi-bin/` | Python CGI scripts |
| `http://127.0.0.1:9090/` | `www/site_b`: a second server, `GET` only |

Try it with `curl`:

```bash
# Get the home page
curl http://127.0.0.1:8080/

# Upload a file, read it back, then delete it
curl -X POST --data-binary @myfile.txt http://127.0.0.1:8080/upload/myfile.txt
curl http://127.0.0.1:8080/upload/myfile.txt
curl -X DELETE http://127.0.0.1:8080/delete/myfile.txt

# Upload like an HTML form does (the name comes from the form data)
curl -F "file=@myfile.txt" http://127.0.0.1:8080/upload/

# Run a CGI script with a query string, and with a POST body
curl "http://127.0.0.1:8080/cgi-bin/env_echo.py?a=1&b=2"
curl -X POST --data "x=42" http://127.0.0.1:8080/cgi-bin/env_echo.py
```

### Configuration file format

The config file uses an nginx-style format. A short example:

```
server {
    listen 127.0.0.1:8080;
    root ./www;
    index index.html;
    client_max_body_size 10000000;

    error_page 404 ./www/errors/404.html;

    cgi .py /usr/bin/python3;
    cgi .php /usr/bin/php-cgi;

    location / {
        allowed_methods GET;
        autoindex off;
    }

    location /upload {
        allowed_methods GET POST DELETE;
        upload_enable on;
        upload_store ./www/uploads_store;
    }

    location /cgi-bin {
        root ./www/cgi-bin;
        allowed_methods GET POST;
        autoindex on;
    }
}
```

Supported directives:

| Directive | Level | Description |
|---|---|---|
| `listen` | server | `host:port` or just `port` |
| `root` | server / location | filesystem root directory |
| `index` | server / location | default file for directory requests |
| `client_max_body_size` | server | max request body in bytes |
| `max_body_size` | location | max request body in bytes for this location |
| `error_page` | server | custom page per status code |
| `cgi` | server / location | file extension and interpreter path |
| `allowed_methods` | location | space-separated list of HTTP methods |
| `autoindex` | location | `on` / `off` — enables directory listing |
| `upload_enable` | location | `on` to allow file uploads |
| `upload_store` | location | directory where uploaded files are saved (default: the location's `root`) |
| `redirect` | location | HTTP redirect (code + target URL) |

## Project structure

```
webserv/
├── config/           # example config files
├── include/          # all header files
├── src/
│   ├── config/       # config file parser
│   ├── handlers/     # static file, directory, upload, delete, CGI handlers
│   ├── sockets/      # socket setup and client state
│   ├── decision.cpp  # picks which handler to use for each request
│   ├── Router.cpp    # matches server and location blocks
│   ├── http_parser*  # HTTP/1.1 request parser
│   ├── http_response* # response builder
│   └── main.cpp
├── www/              # the two test sites used by config/web.conf
└── Makefile
```

## Resources

### Documentation and references

- Our Peers
- [RFC 7230 — HTTP/1.1 Message Syntax and Routing](https://datatracker.ietf.org/doc/html/rfc7230)
- [RFC 7231 — HTTP/1.1 Semantics and Content](https://datatracker.ietf.org/doc/html/rfc7231)
- [RFC 3875 — The Common Gateway Interface (CGI/1.1)](https://datatracker.ietf.org/doc/html/rfc3875)
- [NGINX documentation — server and location blocks](https://nginx.org/en/docs/beginners_guide.html)
- [The Linux `poll()` man page](https://man7.org/linux/man-pages/man2/poll.2.html)

### How AI was used

We used Claude during this project. Here is an honest breakdown of how and where:

- **Understanding HTTP and CGI**: We asked AI to explain parts of the RFC we found confusing, like how chunked transfer encoding works, what CGI environment variables are required, and how `poll()` interacts with pipes. We always cross-checked the explanations against the actual RFC text.
- **Debugging**: When we had a bug we could not find after reading the code for a while, we described the problem to AI and it helped us think through where the issue might be. We never copied a fix without understanding it.
- **Code review**: We used AI to review specific files and point out things we might have missed — for example edge cases in the HTTP parser or the CGI pipe handling. We then discussed the feedback as a team and decided what to apply.

- **What we did not use AI for**: The core logic — the `poll()` event loop, the request state machine, the decision layer, the config parser, and the handler classes — was designed and written by us. We used AI as a reference tool, not as a code generator for the main parts.

## Authors

dqaddomi, malsharq and tbaniatt ([thaqer](https://github.com/thaqer)), 42 Amman.
