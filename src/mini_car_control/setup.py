from setuptools import setup

setup(
    name='mini_car_control',
    version='0.1.0',
    packages=['mini_car_control'],
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/mini_car_control']),
        ('share/mini_car_control', ['package.xml']),
    ],
    install_requires=['setuptools'],
    entry_points={'console_scripts': [
        'lane_follower = mini_car_control.lane_follower:main',
    ]},
)
