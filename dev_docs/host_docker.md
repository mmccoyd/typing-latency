# Docker for host
 
The development container runs on the Docker Engine (rootful `docker-ce`)
from Docker's on repository, not Ubuntu's `docker.io`.
These steps assume a clean Ubuntu 26.04.

Add Docker's key and repository:

```sh
sudo apt install ca-certificates curl
sudo install -m 0755 -d /etc/apt/keyrings
sudo curl -fsSL https://download.docker.com/linux/ubuntu/gpg \
    -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc
```

Write the source (deb822 format), pinned to the 26.04 codename
resolute:

```sh
sudo tee /etc/apt/sources.list.d/docker.sources > /dev/null <<'EOF'
Types: deb
URIs: https://download.docker.com/linux/ubuntu
Suites: resolute
Components: stable
Architectures: amd64
Signed-By: /etc/apt/keyrings/docker.asc
Enabled: yes
EOF
```

Install the engine and the stack the project uses:

```sh
sudo apt update
sudo apt install docker-ce docker-ce-cli containerd.io \
    docker-buildx-plugin docker-compose-plugin
```

Allow your user to run Docker without sudo, then log out and back
in for the group to take effect:

```sh
sudo usermod -aG docker "$USER"
```

Verify:

```sh
docker version
docker run --rm hello-world
```

On an Ubuntu release upgrade, update Suites: to the new codename —
the release upgrader also tends to set Enabled: no, so re-enable it.

