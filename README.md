<a name="readme-top"></a>

#

kb24850@morpheus:~/cs6850-sum25$ g++ -O2 -mavx512f -march=native -std=c++17 cpu_simd_sum.cpp -o cpu_simd_sum

kb24850@morpheus:~/cs6850-sum25$ ./cpu_simd_sum

Starting Naive Kernel...

Sum at (1000,1000): 77

Sum at (2000,2000): 87

Sum at (3000,3000): 87

Sum at (4000,4000): 85

Sum at (5000,5000): 77

Sum at (6000,6000): 75

Sum at (7000,7000): 72

Sum at (8000,8000): 81

Sum at (9000,9000): 0

Starting AVX-512 Kernel...

Sum at (1000,1000): 77

Sum at (2000,2000): 87

Sum at (3000,3000): 87

Sum at (4000,4000): 85

Sum at (5000,5000): 77

Sum at (6000,6000): 75

Sum at (7000,7000): 72

Sum at (8000,8000): 81

Sum at (9000,9000): 85

Starting Tiled Cache Kernel...

Sum at (1000,1000): 77

Sum at (2000,2000): 87

Sum at (3000,3000): 87

Sum at (4000,4000): 85

Sum at (5000,5000): 77

Sum at (6000,6000): 75

Sum at (7000,7000): 72

Sum at (8000,8000): 81

Sum at (9000,9000): 85

Timing Summary (seconds):

Naive:    2.028517

AVX-512:  0.385064

Tiled:    0.962557

All results match across all implementations.

kb24850@morpheus:~/cs6850-sum25$ objdump -d cpu_simd_sum | grep zmm

    1540:       62 f1 7d 48 fe 88 f0    vpaddd -0x10(%rax),%zmm0,%zmm1
    
    154e:       62 f1 fd 48 6f c1       vmovdqa64 %zmm1,%zmm0
    
    1560:       62 d1 fe 48 7f 0c b1    vmovdqu64 %zmm1,(%r9,%rsi,4)
    
    1760:       62 f1 7d 48 fe 8e f0    vpaddd -0x10(%rsi),%zmm0,%zmm1
    
    176e:       62 f1 fd 48 6f c1       vmovdqa64 %zmm1,%zmm0
    
    1785:       62 91 fe 48 7f 4c 8f    vmovdqu64 %zmm1,-0x40(%r15,%r9,4)
    
kb24850@morpheus:~/cs6850-sum25$ 

--------------------------------------------------------------------------------------------------------------------------
== We're Using GitHub Under Protest ==

This project is currently hosted on GitHub.  This is not ideal; GitHub is a
proprietary, trade-secret system that is not Free and Open Souce Software
(FOSS).  We are deeply concerned about using a proprietary system like GitHub
to develop our FOSS project. I have a [website](https://bellKevin.me) where the
project contributors are actively discussing how we can move away from GitHub
in the long term.  We urge you to read about the [Give up GitHub](https://GiveUpGitHub.org) campaign 
from [the Software Freedom Conservancy](https://sfconservancy.org) to understand some of the reasons why GitHub is not 
a good place to host FOSS projects.

If you are a contributor who personally has already quit using GitHub, please
email me at **bellKevin@pm.me** for how to send us contributions without
using GitHub directly.

Any use of this project's code by GitHub Copilot, past or present, is done
without our permission.  We do not consent to GitHub's use of this project's
code in Copilot.

![Logo of the GiveUpGitHub campaign](https://sfconservancy.org/img/GiveUpGitHub.png)

<p align="right">(<a href="#readme-top">back to top</a>)</p>
