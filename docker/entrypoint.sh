#!/bin/bash
# Starts one server: entrypoint.sh <program>, e.g. entrypoint.sh AgentServer
#
#   /srv/vsro           the server folder (Server.cfg, Data, Map, Script, ...), only read
#   /run/openvsro/<program>   the folder the server runs in: program, Server.cfg, logs
set -euo pipefail
shopt -s nullglob nocasematch

die() { echo "entrypoint: $*" >&2; exit 1; }

program=${1:?usage: entrypoint.sh <program>}
[[ -x /opt/openvsro/$program ]] || die "no program $program in this image"
: "${PUBLIC_IP:?PUBLIC_IP is not set (docker/.env)}"
: "${SILK_DATA_HASH_KEY:?SILK_DATA_HASH_KEY is not set (docker/.env)}"

source=/srv/vsro
run=/run/openvsro/$program${RUN_SUFFIX:-}
mkdir -p "$run"
cd "$run"

# The program finds Server.cfg in its own folder, so it has to be a copy and not a link.
cp -f "/opt/openvsro/$program" /opt/openvsro/*.so .

# Links to the data. Not to what belongs to the Windows programs or is written by the servers.
find . -maxdepth 1 -type l -delete
for path in "$source"/*; do
    name=${path##*/}
    case $name in
        server.cfg | crest | download_files | _* | *.exe | *.dll | *.so | *.dmp | *.bat | *log.txt) ;;
        *) [[ -e $name ]] || ln -s "$path" "$name" ;;
    esac
done

# What the servers write starts with the files of the server folder.
seed() {
    mkdir -p "$1"
    for path in "$source"/*; do
        if [[ ${path##*/} == "$1" && -d $path ]]; then cp -r --update=none "$path/." "$1/"; fi
    done
}
case $program in
    DownloadServer) seed download_files ;;
    SR_ShardManager) seed Crest ;;
esac

# Server.cfg: the lines that come from docker/.env, then the file of the server folder. A key
# counts where it stands first; of several "Certification" lines the last one counts.
quote() {
    [[ $2 != *'"'* ]] || die "$1 must not have a \" in it"
    printf '\t%-24s"%s"\n' "$1" "$2"
}
{
    echo "// Written by docker/entrypoint.sh at every start. Change docker/.env or the Server.cfg"
    echo "// of the server folder instead."
    echo "Common"
    echo "{"
    quote PublicIP "$PUBLIC_IP"
    echo "}"
    case $program in
        CertificationServer)
            : "${CERTIFICATION_DB:?CERTIFICATION_DB is not set (docker/.env)}"
            echo "Certification"
            echo "{"
            : "${ACCOUNT_DB:?ACCOUNT_DB is not set (docker/.env)}"
            quote CertificationDBConfig "$CERTIFICATION_DB"
            quote AccountDBConfig "$ACCOUNT_DB"
            quote BillingIP 0.0.0.0
            quote BillingPort "${BILLING_PORT:-15778}"
            # SR_ShardManager ends when the billing pages refuse it.
            quote BillingWhitelistIPs \
                "127.0.0.1,$PUBLIC_IP,${PRIVATE_IP:-$PUBLIC_IP}${BILLING_WHITELIST_IPS:+,$BILLING_WHITELIST_IPS}"
            quote SilkDataHashKey "$SILK_DATA_HASH_KEY"
            echo "}"
            ;;
        SR_GameServer)
            echo "SR_GameServer"
            echo "{"
            quote SilkDataHashKey "$SILK_DATA_HASH_KEY"
            echo "}"
            ;;
        GatewayServer)
            # There is no ImageTrans library for Linux.
            printf 'GatewayServer\n{\n\tIBUVEnabled             "0"\n}\n'
            ;;
    esac
    cfg=
    for path in "$source"/*; do
        if [[ ${path##*/} == server.cfg ]]; then cfg=$path; fi
    done
    [[ -n $cfg ]] || die "no Server.cfg in the server folder (SERVER_DIR)"
    echo
    cat "$cfg"
    # The certification server is asked for its own address.
    if [[ $program == CertificationServer ]]; then
        printf '\nCertification\n{\n\tCertification "%s",%s\n}\n' \
            "${PRIVATE_IP:-$PUBLIC_IP}" "${CERTIFICATION_PORT:-32000}"
    fi
} > Server.cfg.new
chmod 600 Server.cfg.new
mv -f Server.cfg.new Server.cfg

# The servers do not need root.
user=${SERVER_UID:-1000}
group=${SERVER_GID:-1000}
chown -R -P "$user:$group" "$run"
echo "entrypoint: starting $program"
exec setpriv --reuid "$user" --regid "$group" --clear-groups --no-new-privs "./$program"
