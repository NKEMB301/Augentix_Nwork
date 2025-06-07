#!/bin/bash

# Define the base directory for certificate placement
BASE_DIR="Platform/hc1705k/make_rootfs/rootfs_system/usr/share"

# Define output filenames (only the file names)
KEY_FILE="HttpsPrivateKey.pem"
CERT_FILE="Https.crt"

# Full paths to the certificate files
HTTPS_KEY="$BASE_DIR/$KEY_FILE"
HTTPS_CERT="$BASE_DIR/$CERT_FILE"

if [ -f "$HTTPS_KEY" ] && [ -f "$HTTPS_CERT" ]; then
    echo Key already exist..!
    echo "In $HTTPS_KEY & $HTTPS_CERT"

else

    # Certificate details
    DAYS_VALID=730
    KEY_SIZE=2048
    SUBJECT="/C=IN/ST=Gujarat/L=Ahmedabad/O=Adiance/OU=YourDept/CN=yourdomain.com"

    # Generate private key
    openssl genrsa -out "$HTTPS_KEY" $KEY_SIZE

    # Generate self-signed certificate
    openssl req -new -x509 -key "$HTTPS_KEY" -out "$HTTPS_CERT" -days "$DAYS_VALID" -subj "$SUBJECT"

    echo "Private key saved to: $HTTPS_KEY"
    echo "Self-signed certificate saved to: $HTTPS_CERT"
fi
