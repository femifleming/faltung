# Request log

Every request typed while this was being designed and built with Claude Code, in order and as written.

## 2026-11-10

> [Image #2] call it obliqesound, use this logo and color[Image #3] make it this aesthetic but with the color i just gave you instead of orange.

> check the gainstagin for stuff too, the curve on the feilrd recorgs kbob makes it able to turn up the volume way too much too fast.

> make vst and vst3

> go back to it looking organic layout and mirrored, use that logo and color, and use [Image #5] this and [Image #6] this aesthetic of old 90s render plugins, use old style renderings and that pixel quality of windows 2000. but make it mirror synetrical and have an organic layout.

> it looks beautiful. this is perfect, but add more and more layers of green around the main organic shape, almost like its topagraphical. make the outer layers darker and darker. when i switch modes, have the shape morph into the next shape liee the topogrpahy is moving. this resolution and pixel qualty is perfect.

> i want the background to also to always be kind of morphing slowly randomly. also make it a desktop app. the motion and lfo mapping tab i want to be a a huge big pin matrix like the ems synthi.

> randomize also needs to choose a random feild recording

> for the field recordings, the start and end point are contiinuously always slowly slew-ly changing. slowly at the same speed of the background. from what you opened, it seems the frame rate is super low too. make it high 30fps

> make a multichannel iem/sparta encoder instruemnt deviated flocking boid lorenz gravity moved version of this vst called obliqsonic, look at what youve done for mellyloon plugin and the other spatial plugin, the only difference is this is a sound source that receives midi. in the midi pin matrix, also let me map incoming midi cc to things.

> but only do that when youre done with this

> i liked where the different page buttons were before, move them from the bottom.

> in the spatial audio version, when youre ready for it, the feild reocrdings are copied and moving around, each one with its own random modulators for start and end point.

> replace all the names of the field recordings with etheopian numerals.

> make a comprehensive manual pdf for both vsts when you are done

> the morphoing of the background seems to just crossfade between images, it was really dynamically moving and morphoing before, go back to it looking like that.

> i need to close my mac and migrate, can i do that? i will
>   be back

> mak obliqesound and obliqsonic both desktop apps as well and push that. are they?

> open the pdf for me also

> install the latest version on my computer and delete the old verson, on my verion on my computer the displays seem broken, cna you check that?

> when youte done push the new version

> delete all that are not the latest ones and move the latest one to my applications folder

> Its called Obliqsound and Obliqsonic not kia instrument

> rename it all to ObliqSound and
>   ObliqSonic

> i jsut wanted to change the name of the vst so i can find it under ObliqSound and
>   ObliqSonic it doesnt need to be complex

> vst and the app*

> make vst and vst 3 for both

> update the github and remove all old versions from the github and from my computer

> the audio seems to be seriously distorting and low quality, and some of the feield recordings are distorted, i think the original oners from the kia app. the program is super laggy and the gainstaging weird, its clipping on the output and doesnt sound polyphonic up to 16 voices.

> all '!' command you have permission to go
>   ahead and run terminal commands youself

> samples should be 16 bit wav instead of 24 bit

> install it on my mac and remove all old versions, when youre finished, open it

> check obliqesonic as well. make both synth engines for both apps 16 bit. the app is still lagging and glitching hevily on my end when i send it a lot of midi notes.


## 2026-11-12

> continue

> dont use csound use a higher quality sound engine, something that makes sense.
>   try using supercollider for the base.

> i dont think its receiving midi

> midi works. i dont see delay time and feedback anywhere, and wheres the adsr for the synth?

> remove the sampler part entirely from both plugins but keep the aesthetic and design as similar as possible.

> make sure both plugins are supercollider based on the synthesis side

> nevermind, dont remove the sampler part.

> keep the sampler part, push both of these to github. also update github woth a log of everything ive asked for breaked down in a pdf as a log. make sure you update the manual as well. also add a help page to the vst's and standalone desktop apps before you push to github.

> push it all to github when youre done

> make sure latest build of vsts and standalones work on mac windows and linux

> hows the windows testing going

> doesnrt need to be exactly like that but take insperation from other 90s early 2000s vsts and give me a few more options.

> give me other variations inspired by the obliqsound one but different

> what if it was in the style of these gifs, look thru all these pages: https://gifcities.org/search?q=music&offset=0&page_size=200 https://gifcities.org/search?q=computer&offset=0&page_size=200

> i also really like the look of dithered images


1. "for every single app and vst on my github, just make the app logo icon extremely minimal, a letter from this font [Septambres Neau] in some color, on some color background, update all the app icons." (New app icons: one Septambres Neau glyph, one colour on one colour.)

## 2026-12-03

> 2026-12-03: spatial plug-ins at high resolution + CLAP

(2.4.0, faltung 1.5.0: ObliqSonic up to 7th order Ambisonics (64 channels), 7th by default, with an Ambisonic Order parameter and menu; the Audio Unit starts at 3rd; sessions keep their order (a saved order wins; older sessions on a 16-channel track stay 3rd). Each point is encoded every 16 samples instead of once per 64, the Doppler delay read with cubic interpolation.)

> 2026-12-03: forget clap on everything

(No CLAP build: ObliqSonic stays VST3 / AU / LV2 / app, with the 7th-order default and the finer encoding.)
