'''Runner for loading using Linux remoteproc'''

# https://www.kernel.org/doc/Documentation/ABI/testing/sysfs-class-remoteproc

from runners.core import ZephyrBinaryRunner, RunnerCaps, RunnerConfig, BuildConfiguration
import argparse
import shutil

class RemoteprocFlasher(ZephyrBinaryRunner):
    '''Runner for Linux remoteproc.'''

    def __init__ (self,
                runner_cfg: RunnerConfig, args):
        self.elf_file: str = runner_cfg.elf_file or ''
        self.build_cfg = BuildConfiguration(runner_cfg.build_dir)
        self.runner_cfg = runner_cfg
        if args.remoteproc_dir:
            self.remoteproc_dir = args.remoteproc_dir
        else:
            self.remoteproc_dir = '/dev/remoteproc/' + \
                self.build_cfg.options['CONFIG_BOARD_TARGET']
        self.target = self.build_cfg.options['CONFIG_BOARD_TARGET']
        self.firmware_name = 'zephyr/' + self.target.split('/')[-1] + '_zephyr.elf'

    @classmethod
    def name(cls):
        return 'remoteproc'

    @classmethod
    def capabilities(cls):
        return RunnerCaps(commands={'flash'})

    @classmethod
    def do_add_parser(cls, parser):
        parser.add_argument('--remoteproc-dir',
                            help='if given, provide location of remoteproc directory')

    @classmethod
    def do_create(cls, cfg: RunnerConfig, args):
        return RemoteprocFlasher(cfg, args)

    def do_run(self, command, **kwargs):
        print("Command: {} Args: {} Dir: {} Elf_file: {}".format(command,kwargs,self.remoteproc_dir,self.elf_file))
        if command == "flash":
            state = self.__read_sysfs(self.remoteproc_dir+'/state')
            print("Current state: {}".format(state))
            if state == "running":
                print("sorry, already running and we can't and won't stop")
            elif state == "offline":
                print("awesome, let's go!")
                state = self.__write_sysfs(self.remoteproc_dir+'/firmware', 
                    self.firmware_name)
                print("copying {} to {}".format(self.elf_file, '/lib/firmware/'+self.firmware_name))
                shutil.copy(self.elf_file, '/lib/firmware/' + self.firmware_name)
                state = self.__write_sysfs(self.remoteproc_dir+'/state', 
                    "start")
            print("should have opened and closed by now")

    def __read_sysfs(self, path):
        content = ""
        with open(path) as f:
            content = f.read().strip()
        return(content)

    def __write_sysfs(self, path, content):
        success = False
        with open(path, "w") as f:
            f.write(content)
            f.flush
            success = True
        return(success)
