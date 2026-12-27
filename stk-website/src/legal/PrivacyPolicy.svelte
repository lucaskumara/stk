<script lang="ts">
  import { repoUrl } from '../repo';
  import LegalPage from './LegalPage.svelte';
</script>

<LegalPage title="Privacy policy" updated="December 27, 2026">
  <p>This policy covers everything STK makes: this website, the chat overlay, and the STK Chat and STK Multistream plugins for OBS. "We" means the individual developer who runs STK. STK is not a company.</p>

  <h2>What we collect</h2>
  <p>
    We don't collect or store your data through the website, the overlay or the plugins. STK has no accounts of its own,
    no database and no analytics, and we don't sell data. Some data does go to other services so that STK can
    work, as described below. If you open an issue on GitHub, we can see what you post there, as anyone can.
  </p>

  <h2>Chat Overlay</h2>
  <ul>
    <li>
      <strong>Channel names and settings.</strong> The channels you add and how you style the overlay are part of the
      overlay link you copy. Anyone you give the link to can see them, and Cloudflare, which hosts the overlay, receives
      them each time the link is opened. We don't keep a copy.
    </li>
    <li>
      <strong>Public live chat.</strong> While the overlay or its live preview is open, your browser or OBS reads the
      public chat of those channels: messages, display names, badges, name colors and account IDs. It uses them only to
      show the chat, hide bots and remove messages that moderators delete. They are held in memory and gone when the
      page closes.
    </li>
  </ul>
  <p>The overlay sets no cookies, never asks you to sign in, and can't post or change anything on your channels.</p>

  <h2>YouTube API Services</h2>
  <p>
    The chat overlay uses YouTube API Services to check that a YouTube channel exists, find its live stream and show that
    stream's public chat. These requests go through STK's own server code, which runs on Cloudflare. It passes them to
    YouTube and the answers back, and stores none of it. It uses your IP address only to limit how many requests one
    visitor can make, and doesn't send it to YouTube. By using the overlay with YouTube you agree to the
    <a href="https://www.youtube.com/t/terms">YouTube Terms of Service</a>. Google handles data as described in the
    <a href="https://policies.google.com/privacy">Google Privacy Policy</a>.
  </p>
  <p>
    The overlay never has access to your Google account, so there is no access to remove. You can review the apps that do
    on your <a href="https://myaccount.google.com/connections">Google account's connections page</a>.
  </p>

  <h2>STK Chat</h2>
  <ul>
    <li><strong>Settings.</strong> Your channel names and layout are saved in OBS's plugin settings folder on your computer.</li>
    <li>
      <strong>Chats and sign-ins.</strong> Each chat is the platform's own page. If you sign in there, you are signing in
      to that platform, and its cookies are kept on your computer so you stay signed in. STK Chat never sees your
      password.
    </li>
    <li><strong>YouTube.</strong> To find your live stream, the plugin loads your channel's public page from youtube.com.</li>
  </ul>

  <h2>STK Multistream</h2>
  <ul>
    <li>
      <strong>Settings and stream keys.</strong> These are saved in OBS's plugin settings folder on your computer. On
      Windows, stream keys are encrypted for your Windows user.
    </li>
    <li>
      <strong>Streaming.</strong> Your video, audio and stream key go straight from OBS to the platforms you switch on.
    </li>
  </ul>

  <h2>Services you connect to</h2>
  <p>
    These services receive your IP address and basic details about your browser or OBS when you use the parts of STK that
    need them. Each has its own privacy policy:
  </p>
  <ul>
    <li>
      <a href="https://docs.github.com/site-policy/privacy-policies/github-privacy-statement">GitHub</a> hosts the
      plugin downloads.
    </li>
    <li>
      <a href="https://www.cloudflare.com/privacypolicy/">Cloudflare</a> hosts this website, the overlay and its server
      code.
    </li>
    <li>
      <a href="https://www.twitch.tv/p/legal/privacy-notice/">Twitch</a>, when you use Twitch with STK. The overlay page
      also loads its sample chat's badge images from Twitch.
    </li>
    <li><a href="https://policies.google.com/privacy">YouTube</a>, when you use YouTube with an STK plugin.
      The overlay reaches YouTube through STK's server code instead.</li>
    <li>
      <a href="https://kick.com/privacy-policy">Kick</a>, when you use Kick with STK. Its chat reaches the overlay through
      Pusher, a service owned by <a href="https://bird.com/legal/privacy">Bird</a>.
    </li>
  </ul>

  <h2>Deleting your data</h2>
  <p>
    We store no data about you, so there is nothing for us to delete. For the overlay, remove its Browser source from OBS and delete the link. For a plugin,
    sign out of any platform you signed in to, remove the plugin, and delete its folder from OBS's plugin settings.
  </p>

  <h2>Changes and questions</h2>
  <p>
    If this policy changes, the new version will be posted here with a new date. For questions, open an issue on
    <a href="{repoUrl}/issues">GitHub</a>. Issues are public, so leave out anything private.
  </p>
</LegalPage>
