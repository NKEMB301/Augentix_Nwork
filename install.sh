#! /bin/sh

SBOM="SBOM"
AUG_BOOT="uboot"
AUG_KERNEL="linux_6.1.102"

UBOOT_DIR="$SBOM/$AUG_BOOT"
KERNEL_DIR="$SBOM/$AUG_KERNEL"

AUG_BOOT_GIT="git@github.com:Adiance-Embedded/uboot.git"
AUG_KERNEL_GIT="git@github.com:Adiance-Embedded/linux_6.1.102.git"



# Function to clone the given git repo's
function clone_git_repo() {

    echo "Fetching the $1"
    
    # Clone the given git repo
    cd "$SBOM" && git clone "$2"

    # Pull the latest code
    cd "$1" && git pull
    cd ../..
}


# Check the SBOM directory is exist or not
if [ -d "$SBOM" ]; then 
    echo "SBOM is already exist"


    # Check the u-boot code is exist or not
    if [ -d "$UBOOT_DIR" ]; then 
        echo "U-boot is already exist"

    else
        # Clone the u-boot code
        clone_git_repo "$AUG_BOOT" "$AUG_BOOT_GIT"
    fi
    

    # Check the kernel code is exist or not
    if [ -d "$KERNEL_DIR" ]; then 
        echo "Linux kernel is already exist"

    else
        # Clone the kernel code
        clone_git_repo "$AUG_KERNEL" "$AUG_KERNEL_GIT"
    fi


# No SBOM directory
else
    echo "Create a SBOM directory"
    mkdir $SBOM

    # Clone the u-boot code
    clone_git_repo "$AUG_BOOT" "$AUG_BOOT_GIT"

    # Clone the kernel code
    clone_git_repo "$AUG_KERNEL" "$AUG_KERNEL_GIT"

fi