#!/bin/bash

# Define the base directory for certificate placement
BASE_DIR="Platform/hc1705k/make_rootfs/rootfs_system/usr/share"

# Define output filenames (only the file names)
KEY_FILE="HttpsPrivateKey.pem"
CERT_FILE="Https.crt"

# Full paths to the certificate files
KEY_PATH="$BASE_DIR/$KEY_FILE"
CERT_PATH="$BASE_DIR/$CERT_FILE"

# Certificate details
DAYS_VALID=730
KEY_SIZE=2048
SUBJECT="/C=IN/ST=Gujarat/L=City/O=YourOrg/OU=YourDept/CN=yourdomain.com"

# Create the cert directory if it doesn't exist
mkdir -p "$BASE_DIR"

# Generate private key
openssl genrsa -out "$KEY_PATH" $KEY_SIZE

# Generate self-signed certificate
openssl req -new -x509 -key "$KEY_PATH" -out "$CERT_PATH" -days "$DAYS_VALID" -subj "$SUBJECT"

echo "Private key saved to: $KEY_PATH"
echo "Self-signed certificate saved to: $CERT_PATH"


