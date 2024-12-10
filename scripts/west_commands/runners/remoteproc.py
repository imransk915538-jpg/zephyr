'''Runner for loading using Linux remoteproc'''

from runners.core import ZephyrBinaryRunner, RunnerCaps, RunnerConfig, BuildConfiguration
import argparse

class RemoteprocFlasher(ZephyrBinaryRunner):
    '''Runner for Linux remoteproc.'''

    def __init__ (self,
                runner_cfg: RunnerConfig):
        self.elf_file: str = runner_cfg.elf_file or ''
        self.build_cfg = BuildConfiguration(runner_cfg.build_dir)

    @classmethod
    def name(cls):
        return 'remoteproc'

    @classmethod
    def capabilities(cls):
        return RunnerCaps(commands={'flash'})

    @classmethod
    def do_add_parser(cls, parser):
        pass

    @classmethod
    def do_create(cls, cfg: RunnerConfig, args):
        return RemoteprocFlasher(cfg)

    def do_run(self, command, **kwargs):
        print("Command: {} Args: {} Elf_file: {} Build_cfg: {}".format(command,kwargs,self.elf_file,self.build_cfg.options))
