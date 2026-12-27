<script lang="ts">
  import { repoUrl } from '../repo';
  import LegalPage from './LegalPage.svelte';
</script>

<LegalPage title="Terms of service" updated="December 27, 2026">
  <p>
    These terms cover everything STK makes: this website, the chat overlay, and the STK Chat and STK Multistream plugins
    for OBS. By using them, you agree to these terms. If you don't agree, don't use them.
  </p>
  <p>"We" and "us" mean the individual developer who runs STK. STK is not a company.</p>

  <h2>Free, with no guarantees</h2>
  <p>
    STK is free and provided as is, without warranty of any kind. Any part of it may change, break or stop working at any
    time. YouTube chat in the overlay has a daily limit shared by everyone who uses it, and stops for the day when that
    runs out.
  </p>

  <h2>The plugins' license</h2>
  <p>
    The plugins are open source under the GNU General Public License, version 2. You can use, change and share them as it
    allows. If these terms and that license disagree about the plugins, the license applies. It is included with the code
    for <a href="{repoUrl}/blob/main/stk-chat/LICENSE">STK Chat</a> and
    <a href="{repoUrl}/blob/main/stk-multistream/LICENSE">STK Multistream</a>.
  </p>

  <h2>YouTube, Twitch and Kick</h2>
  <p>
    The chat overlay uses YouTube API Services. By using it with YouTube, you agree to be bound by the
    <a href="https://www.youtube.com/t/terms">YouTube Terms of Service</a>.
  </p>
  <p>
    You are responsible for following the rules of every platform you use with STK, including any on streaming to several
    platforms at once. STK is not affiliated with or endorsed by OBS, YouTube, Twitch or Kick.
  </p>

  <h2>Your responsibilities</h2>
  <p>
    Chat messages come from viewers, not from us, and STK does not check them. You are responsible for what appears on
    your stream, and for keeping your stream keys and accounts safe.
  </p>

  <h2>Acceptable use of the website and overlay</h2>
  <p>
    Don't use them to break the law or a platform's rules, and don't deliberately use up the shared YouTube limit or disrupt them for others.
  </p>

  <h2>Liability</h2>
  <p>
    As far as the law allows, we are not liable for any loss or damage from using or being unable to use
    STK, such as a failed stream, lost income or action a platform takes on your account. Nothing in these terms takes
    away rights that the law doesn't allow to be waived.
  </p>

  <h2>Privacy</h2>
  <p>The <a href="../privacy/">privacy policy</a> explains what STK does with data.</p>

  <h2>If part of these terms doesn't apply</h2>
  <p>If a court finds any part of these terms invalid, the rest still applies.</p>

  <h2>Changes and questions</h2>
  <p>
    If these terms change, the new version will be posted here with a new date, and applies from then on. For questions, open an issue on
    <a href="{repoUrl}/issues">GitHub</a>. Issues are public, so leave out anything private.
  </p>
</LegalPage>
