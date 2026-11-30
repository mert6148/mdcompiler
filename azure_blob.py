"""List blobs from an Azure Storage container.

PowerShell setup:
    az login
    $env:AZURE_STORAGE_ACCOUNT_URL = "https://<account>.blob.core.windows.net"
    $env:AZURE_STORAGE_CONTAINER_NAME = "<container>"
    python -m pip install azure-identity azure-storage-blob
    python .\azure_blob.py

The account URL and container can also be supplied with --account-url and
--container. Authentication uses DefaultAzureCredential; no storage key is
stored in this file.
"""

import argparse
import os
import sys


def main() -> int:
    parser = argparse.ArgumentParser(
        description="List blobs in an Azure container."
    )
    parser.add_argument(
        "--account-url",
        default=os.environ.get("AZURE_STORAGE_ACCOUNT_URL"),
        help="Storage account URL (or set AZURE_STORAGE_ACCOUNT_URL).",
    )
    parser.add_argument(
        "--container",
        default=os.environ.get("AZURE_STORAGE_CONTAINER_NAME"),
        help="Container name (or set AZURE_STORAGE_CONTAINER_NAME).",
    )
    args = parser.parse_args()

    if not args.account_url:
        parser.error("provide --account-url or set AZURE_STORAGE_ACCOUNT_URL")
    if not args.container:
        parser.error("provide --container or set AZURE_STORAGE_CONTAINER_NAME")

    from azure.core.exceptions import AzureError
    from azure.identity import DefaultAzureCredential
    from azure.storage.blob import BlobServiceClient

    credential = DefaultAzureCredential()
    try:
        service_client = BlobServiceClient(
            account_url=args.account_url,
            credential=credential,
        )
        container_client = service_client.get_container_client(args.container)
        blobs = container_client.list_blobs()
        found_blob = False
        for blob in blobs:
            print(blob.name)
            found_blob = True
        if not found_blob:
            print("Container is empty.")
    except AzureError as error:
        print(f"Azure Storage error: {error}", file=sys.stderr)
        return 1
    finally:
        credential.close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
