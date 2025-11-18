# DKVS - Distributed Key-Value Store

This project implements a simplified **Distributed Key-Value Store (DKVS)** in C, inspired by the core ideas of Amazon Dynamo.
It is a peer-to-peer distributed hash table where key–value data is stored and replicated across multiple servers.

**Only the `done/` directory was implemented by us.**
All other files belong to EPFL as part of the official course framework.

## Project Goals

- Understand distributed systems and peer-to-peer architectures
- Implement a simple distributed hash table in C
- Support basic key–value operations across multiple servers
- Handle concurrent client requests safely

## Start servers (example)

```bash
killall dkvs-server
cut -d' ' -f 1-2 servers.txt | sort -u | while read line; do
    i=$(($i + 1))
    ./dkvs-server $line > LOG$i.txt 2>&1 &
done
```

## Using the Client

General command syntax:

```bash
./dkvs-client <COMMAND> [-r R] [-w W] [-n N] -- [ARGUMENTS]
```

### Available commands

- **help** — display help
- **get** — retrieve the value for a given key
- **put** — store a key–value pair
- **cat** — concatenate values from several keys and store the result under a new key
- **substr** — extract a substring from an existing value
- **find** — search for a value inside another and return the index or -1

---
