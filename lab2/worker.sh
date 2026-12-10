#!/bin/sh

SHARED_DIR="/shared"
LOCK_FILE="$SHARED_DIR/.lock"
CONTAINER_ID=$(hostname)
COUNTER=0

trap 'exit 0' TERM INT

while true; do
    NEXT_COUNT=$((COUNTER + 1))

    CREATED_FILE=$(
        flock -x 200
        i=1
        TARGET=""
        while [ "$i" -le 999 ]; do
            NAME=$(printf "%03d" "$i")
            if [ ! -e "$SHARED_DIR/$NAME" ]; then
                TARGET="$NAME"
                break
            fi
            i=$((i + 1))
        done

        if [ -n "$TARGET" ]; then
            printf "%s %d\n" "$CONTAINER_ID" "$NEXT_COUNT" > "$SHARED_DIR/$TARGET"
            echo "$TARGET"
        fi
    ) 200>"$LOCK_FILE"

    if [ -z "$CREATED_FILE" ]; then
        break
    fi

    COUNTER=$NEXT_COUNT
    sleep 1

    (
        flock -x 200
        rm -f "$SHARED_DIR/$CREATED_FILE"
    ) 200>"$LOCK_FILE"

    sleep 1
done
EOF
