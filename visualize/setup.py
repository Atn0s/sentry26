from setuptools import setup
import os

package_name = 'visualize'

setup(
    name=package_name,
    version='0.0.1',
    packages=[package_name],  # Python模块目录
    data_files=[
        ('share/ament_index/resource_index/packages',
         ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        # 这里路径必须相对 setup.py
        ('share/' + package_name + '/launch',
         [os.path.join('launch', 'visualize_launch.py')]),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='root',
    maintainer_email='sentry@robot.com',
    description='Python visualize package with launch',
    license='Apache-2.0',
    entry_points={
        'console_scripts': [
            'odom_transformer = visualize.odom_transformer:main',
            'odom_visualizer = visualize.odom_visualizer:main',
        ],
    },
)
