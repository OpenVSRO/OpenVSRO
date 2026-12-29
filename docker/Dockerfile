# The Linux servers in one image; docker-compose.yml starts it once per server. docs/DOCKER.md
#
# SERVERS=release (default) takes the programs of a GitHub release, SERVERS=source builds this
# checkout. The build context is the root of the repository.
ARG SERVERS=release

FROM ubuntu:24.04 AS release
ARG OPENVSRO_VERSION=v0.0.36
ARG OPENVSRO_SHA256=0597dfcabe4daeda937113056b93f4b3a42e56c01bb295e7388619d374dd9b97
ADD https://github.com/OpenVSRO/OpenVSRO/releases/download/${OPENVSRO_VERSION}/OpenVSRO-Linux-${OPENVSRO_VERSION}.tar.gz /servers.tar.gz
RUN echo "${OPENVSRO_SHA256}  /servers.tar.gz" | sha256sum -c - \
 && mkdir /servers && tar -xzf /servers.tar.gz -C /servers --strip-components=1

FROM ubuntu:24.04 AS source
RUN apt-get update -qq \
 && apt-get install -y -qq --no-install-recommends g++-14 ninja-build python3 unixodbc-dev \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN python3 Platform/Linux/build.py \
 && ninja -f build/linux/build.ninja servers \
 && mkdir /servers && cp build/linux/bin/* /servers/ && strip --strip-debug /servers/*

FROM ${SERVERS} AS servers

FROM ubuntu:24.04
# locales: the iconv tables of the code pages. iproute2, socat: the "net" service.
RUN apt-get update -qq \
 && apt-get install -y -qq --no-install-recommends \
        iproute2 locales socat tdsodbc tzdata unixodbc \
 && rm -rf /var/lib/apt/lists/* \
 && printf '[SQL Server]\nDescription=FreeTDS\nDriver=/usr/lib/x86_64-linux-gnu/odbc/libtdsodbc.so\n' \
        > /etc/odbcinst.ini
# FreeTDS has no default port for a SERVER= without one.
ENV TDSPORT=1433
COPY --from=servers /servers /opt/openvsro
COPY docker/entrypoint.sh docker/net.sh docker/sqlbrowser.sh /usr/local/bin/
RUN chmod 755 /usr/local/bin/*.sh /opt/openvsro/*
ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]
