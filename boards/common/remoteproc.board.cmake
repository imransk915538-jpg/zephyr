# SPDX-License-Identifier: Apache-2.0
board_set_flasher_ifnset(remoteproc)
board_finalize_runner_args(remoteproc --remoteproc-dir ${REMOTEPROC_DIR_DEFAULT})