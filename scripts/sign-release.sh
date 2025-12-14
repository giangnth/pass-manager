#!/bin/bash
# Sign all release files
KEY_ID="team@passmanager.org"

echo "Signing artifacts with key: $KEY_ID"

# Loop through artifacts
for file in *.tar.gz *.AppImage *.deb *.flatpak; do
    if [ -f "$file" ]; then
        echo "Signing $file..."
        # gpg --default-key $KEY_ID --detach-sign --armor $file
        # sha256sum $file > ${file}.sha256
        echo "Mock Signature created for $file"
    fi
done

# Create checksums file
if ls *.tar.gz *.AppImage *.deb *.flatpak 1> /dev/null 2>&1; then
    sha256sum *.tar.gz *.AppImage *.deb *.flatpak > SHA256SUMS
    # gpg --default-key $KEY_ID --clear-sign SHA256SUMS
    echo "SHA256SUMS generated"
else 
    echo "No artifacts found to sign."
fi
